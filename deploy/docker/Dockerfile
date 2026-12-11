# syntax=docker/dockerfile:1.7
# ControlCore production image: builds the C++20 pybind11 core, the React UI
# and a non-root runtime. Build from the repository root:
#   docker build -f deploy/docker/Dockerfile -t controlcore-api .

FROM python:3.15-slim AS core
RUN apt-get update \
    && apt-get install -y --no-install-recommends build-essential \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY setup.py ./
COPY bindings ./bindings
COPY include ./include
COPY api/build_extension.sh ./api/build_extension.sh
RUN pip install --no-cache-dir pybind11==3.1.0 setuptools==84.2.1 \
    && PYTHON=python3 sh api/build_extension.sh

FROM node:26-slim AS ui
WORKDIR /ui
COPY ui/package.json ui/package-lock.json ./
RUN npm ci --no-audit --no-fund
COPY ui ./
RUN npm run build

FROM python:3.15-slim AS runtime
ENV PYTHONDONTWRITEBYTECODE=1 \
    PYTHONUNBUFFERED=1 \
    PYTHONPATH=/app/api
RUN groupadd --system --gid 10001 controlcore \
    && useradd --system --uid 10001 --gid controlcore --home /app controlcore
WORKDIR /app
COPY api/requirements.txt ./api/requirements.txt
RUN pip install --no-cache-dir -r api/requirements.txt
COPY api/*.py ./api/
COPY --from=core /src/api/controlcore_core*.so ./api/
COPY --from=ui /ui/dist ./ui/dist
RUN mkdir -p /app/.controlcore && chown -R controlcore:controlcore /app
USER controlcore
EXPOSE 8000
HEALTHCHECK --interval=15s --timeout=3s --start-period=20s --retries=3 \
    CMD python -c "import urllib.request; urllib.request.urlopen('http://127.0.0.1:8000/api/v1/ready', timeout=2)"
# The API is only reachable through Caddy (compose exposes it internally and
# AWS binds it to 127.0.0.1), so forwarded client addresses are trusted for
# per-client rate limiting and logs.
CMD ["python", "-m", "uvicorn", "main:app", "--host", "0.0.0.0", "--port", "8000", "--workers", "1", "--proxy-headers", "--forwarded-allow-ips=*"]
