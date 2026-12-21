FROM python:3.12-slim

ENV PYTHONDONTWRITEBYTECODE=1 \
    PYTHONUNBUFFERED=1 \
    EDGE_HUB_HOST=0.0.0.0 \
    EDGE_HUB_PORT=8080 \
    EDGE_HUB_DB=/data/agis-edge.db

RUN useradd --system --uid 10001 --create-home agis
WORKDIR /app
COPY edge_hub.py /app/edge_hub.py
COPY static /app/static
RUN mkdir -p /data && chown -R agis:agis /data /app
USER agis
EXPOSE 8080
VOLUME ["/data"]
CMD ["python", "/app/edge_hub.py"]
