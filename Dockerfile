# SPDX-FileCopyrightText: 2026 Mélik Lemariey
# SPDX-License-Identifier: Apache-2.0
FROM debian:bookworm-slim@sha256:99c0b25c46d0214d5a2091092e7908907dcaecd6a962cde0ac700acee222b6f3
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates g++ make python3 unzip zstd && \
    rm -rf /var/lib/apt/lists/*
COPY scripts/install_tools.py scripts/TOOLCHAIN.json /bootstrap/scripts/
RUN python3 /bootstrap/scripts/install_tools.py --prefix /opt/verification-tools
ENV LEAN=/opt/verification-tools/lean-4.19.0-linux/bin/lean
ENV LAKE=/opt/verification-tools/lean-4.19.0-linux/bin/lake
ENV ESBMC=/opt/verification-tools/esbmc/release/bin/esbmc
WORKDIR /work
CMD ["./scripts/verify.sh"]

