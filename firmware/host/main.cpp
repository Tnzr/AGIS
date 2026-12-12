#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

#include "agis/controller.hpp"
#include "agis/json.hpp"

namespace {

class VirtualClock final : public agis::IClock {
public:
    explicit VirtualClock(std::uint64_t step_ms) : step_ms_(step_ms) {}
    std::uint64_t millis() override { return now_ms_; }
    void advance() { now_ms_ += step_ms_; }
private:
    std::uint64_t now_ms_ = 0;
    std::uint64_t step_ms_;
};

class SimulatedPlant final : public agis::ISensorInput, public agis::IActuatorOutput {
public:
    agis::SensorSample read() override {
        flow_lpm_ += 0.35 * ((3.0 * pump_duty_) - flow_lpm_);
        temperature_c_ += (31.0 - temperature_c_) * 0.01 - fan_duty_ * 0.08;
        humidity_percent_ += (72.0 - humidity_percent_) * 0.01 - fan_duty_ * 0.10;

        agis::SensorSample sample;
        sample.temperature_c = temperature_c_;
        sample.humidity_percent = humidity_percent_;
        sample.flow_lpm = flow_lpm_;
        sample.temperature_valid = true;
        sample.humidity_valid = true;
        sample.flow_valid = true;
        return sample;
    }

    bool write(const agis::ActuatorCommand &command) override {
        pump_duty_ = agis::clamp01(command.pump_duty);
        fan_duty_ = agis::clamp01(command.fan_duty);
        return true;
    }

private:
    double flow_lpm_ = 0.0;
    double temperature_c_ = 32.0;
    double humidity_percent_ = 68.0;
    double pump_duty_ = 0.0;
    double fan_duty_ = 0.0;
};

std::string telemetryJson(const agis::Telemetry &telemetry) {
    char buffer[1024];
    if (!agis::telemetryToJson(telemetry, buffer, sizeof(buffer))) {
        return {};
    }
    return buffer;
}

struct HttpResponse {
    int status = 0;
    std::string body;
};

class HttpConnection {
public:
    static HttpResponse request(const std::string &host, const std::string &port,
                                const std::string &method, const std::string &path,
                                const std::string &body = "", const std::string &bearer_token = "") {
        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        addrinfo *addresses = nullptr;
        if (getaddrinfo(host.c_str(), port.c_str(), &hints, &addresses) != 0) {
            return {};
        }

        int fd = -1;
        for (auto *address = addresses; address; address = address->ai_next) {
            fd = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
            if (fd >= 0 && connect(fd, address->ai_addr, address->ai_addrlen) == 0) {
                break;
            }
            if (fd >= 0) {
                close(fd);
                fd = -1;
            }
        }
        freeaddrinfo(addresses);
        if (fd < 0) {
            return {};
        }

        timeval timeout{};
        timeout.tv_sec = 5;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

        std::ostringstream wire;
        wire << method << " " << path << " HTTP/1.1\r\n"
             << "Host: " << host << "\r\n"
             << "Connection: close\r\n"
             << "Content-Type: application/json\r\n";
        if (!bearer_token.empty()) {
            wire << "Authorization: Bearer " << bearer_token << "\r\n";
        }
        wire << "Content-Length: " << body.size() << "\r\n\r\n"
             << body;
        const std::string request_text = wire.str();
        size_t sent = 0;
        while (sent < request_text.size()) {
            const ssize_t n = send(fd, request_text.data() + sent, request_text.size() - sent, 0);
            if (n <= 0) {
                close(fd);
                return {};
            }
            sent += static_cast<size_t>(n);
        }

        std::string raw;
        char buffer[4096];
        while (true) {
            const ssize_t n = recv(fd, buffer, sizeof(buffer), 0);
            if (n <= 0) {
                break;
            }
            raw.append(buffer, static_cast<size_t>(n));
        }
        close(fd);

        HttpResponse response;
        const auto first_space = raw.find(' ');
        if (first_space != std::string::npos) {
            response.status = std::atoi(raw.c_str() + first_space + 1);
        }
        const auto header_end = raw.find("\r\n\r\n");
        if (header_end != std::string::npos) {
            response.body = raw.substr(header_end + 4);
            const std::string headers = raw.substr(0, header_end);
            const auto length_pos = headers.find("Content-Length:");
            if (length_pos != std::string::npos) {
                const auto expected = std::strtoull(headers.c_str() + length_pos + 15, nullptr, 10);
                if (response.body.size() < expected) {
                    return {};
                }
            }
        }
        return response;
    }
};

bool extractNumber(const std::string &json, const std::string &key, double &value) {
    const std::string needle = "\"" + key + "\"";
    auto pos = json.find(needle);
    if (pos == std::string::npos) {
        return false;
    }
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) {
        return false;
    }
    try {
        value = std::stod(json.substr(pos + 1));
        return true;
    } catch (...) {
        return false;
    }
}

bool extractString(const std::string &json, const std::string &key, std::string &value) {
    const std::string needle = "\"" + key + "\"";
    auto pos = json.find(needle);
    if (pos == std::string::npos) {
        return false;
    }
    pos = json.find(':', pos + needle.size());
    pos = json.find('"', pos + 1);
    if (pos == std::string::npos) {
        return false;
    }
    const auto end = json.find('"', pos + 1);
    if (end == std::string::npos) {
        return false;
    }
    value = json.substr(pos + 1, end - pos - 1);
    return true;
}

class HttpEdgeTransport final : public agis::ICommandTransport {
public:
    HttpEdgeTransport(std::string host, std::string port, std::string node_id, std::string bearer_token)
        : host_(std::move(host)), port_(std::move(port)), node_id_(std::move(node_id)), bearer_token_(std::move(bearer_token)) {}

    bool publishTelemetry(const agis::Telemetry &telemetry) override {
        const auto response = HttpConnection::request(host_, port_, "POST", "/api/v1/telemetry", telemetryJson(telemetry), bearer_token_);
        return response.status >= 200 && response.status < 300;
    }

    bool fetchCommand(agis::ControlState &state) override {
        const auto response = HttpConnection::request(host_, port_, "GET", "/api/v1/commands/pending?node_id=" + node_id_, "", bearer_token_);
        if (response.status != 200 || response.body.empty()) {
            return false;
        }

        bool changed = false;
        double number = 0.0;
        if (extractNumber(response.body, "target_flow_lpm", number) && number >= 0.0) {
            state.config.target_flow_lpm = number;
            changed = true;
        }
        if (extractNumber(response.body, "target_temperature_c", number)) {
            state.config.target_temperature_c = number;
            changed = true;
        }
        if (extractNumber(response.body, "target_humidity_percent", number)) {
            state.config.target_humidity_percent = number;
            changed = true;
        }
        std::string mode;
        if (extractString(response.body, "mode", mode)) {
            agis::ControlMode parsed;
            if (agis::modeFromName(mode.c_str(), parsed)) {
                state.mode = parsed;
                changed = true;
            }
        }
        if (extractNumber(response.body, "pump_duty", number)) {
            state.manual_command.pump_duty = agis::clamp01(number);
            changed = true;
        }
        if (extractNumber(response.body, "fan_duty", number)) {
            state.manual_command.fan_duty = agis::clamp01(number);
            changed = true;
        }
        if (changed && extractNumber(response.body, "command_id", number)) {
            pending_command_id_ = static_cast<long long>(number);
        }
        return changed;
    }

    void commandApplied(const agis::ControlState &) override {
        if (pending_command_id_ < 0) {
            return;
        }
        HttpConnection::request(host_, port_, "POST", "/api/v1/commands/" + std::to_string(pending_command_id_) + "/ack", "{}", bearer_token_);
        pending_command_id_ = -1;
    }

private:
    std::string host_;
    std::string port_;
    std::string node_id_;
    std::string bearer_token_;
    long long pending_command_id_ = -1;
};

struct EdgeUrl {
    std::string host;
    std::string port = "8080";
};

EdgeUrl parseEdgeUrl(std::string url) {
    constexpr const char prefix[] = "http://";
    if (url.rfind(prefix, 0) == 0) {
        url = url.substr(sizeof(prefix) - 1);
    }
    const auto slash = url.find('/');
    if (slash != std::string::npos) {
        url = url.substr(0, slash);
    }
    EdgeUrl parsed;
    const auto colon = url.rfind(':');
    if (colon != std::string::npos) {
        parsed.host = url.substr(0, colon);
        parsed.port = url.substr(colon + 1);
    } else {
        parsed.host = url;
    }
    return parsed;
}

void usage(const char *program) {
    std::cerr << "Usage: " << program << " [--node-id NAME] [--iterations N] [--interval-ms MS] [--edge http://host:port]\n";
}

}  // namespace

int main(int argc, char **argv) {
    std::string node_id = "host-sim-01";
    int iterations = 120;
    std::uint64_t interval_ms = 5000;
    std::string edge_url;
    std::string edge_token;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto next = [&](const char *name) -> std::string {
            if (i + 1 >= argc) {
                usage(argv[0]);
                std::exit(2);
            }
            (void)name;
            return argv[++i];
        };
        if (arg == "--node-id") node_id = next("node-id");
        else if (arg == "--iterations") iterations = std::stoi(next("iterations"));
        else if (arg == "--interval-ms") interval_ms = std::stoull(next("interval-ms"));
        else if (arg == "--edge") edge_url = next("edge");
        else if (arg == "--help") { usage(argv[0]); return 0; }
        else { usage(argv[0]); return 2; }
    }

    SimulatedPlant plant;
    VirtualClock clock(interval_ms);
    agis::GreenhouseController controller(plant, plant, clock);
    controller.setNodeIdentity(node_id.c_str());

    std::unique_ptr<agis::ICommandTransport> owned_transport;
    agis::ICommandTransport *transport = nullptr;
    const char *env_token = std::getenv("AGIS_EDGE_TOKEN");
    if (env_token) {
        edge_token = env_token;
    }

    if (!edge_url.empty() && edge_token.empty()) {
        std::cerr << "AGIS_EDGE_TOKEN is required when --edge is used\n";
        return 2;
    }

    if (!edge_url.empty()) {
        const auto edge = parseEdgeUrl(edge_url);
        owned_transport = std::make_unique<HttpEdgeTransport>(edge.host, edge.port, node_id, edge_token);
        transport = owned_transport.get();
    } else {
        owned_transport = std::make_unique<agis::NullCommandTransport>();
        transport = owned_transport.get();
    }

    for (int i = 0; i < iterations; ++i) {
        auto telemetry = controller.step(*transport);
        telemetry.node_id = node_id.c_str();
        std::cout << telemetryJson(telemetry) << '\n';
        clock.advance();
    }
    return 0;
}
