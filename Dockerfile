# Dockerfile - runs the Vibe Compilers web version in a container (used by Render).
#
# What it does:
#   1. starts from a small Linux image that already has Python
#   2. installs Flex, Bison, GCC and Make (the tools our compiler is built with)
#   3. builds the compiler (make) and runs ALL tests - if one fails, the
#      image is not built, so a broken compiler is never put online
#   4. starts web/server.py, listening on the port Render gives us
#
# Try it on your own PC (needs Docker Desktop):
#   docker build -t vibe-compilers .
#   docker run -p 10000:10000 vibe-compilers        then open http://localhost:10000

FROM python:3.12-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends flex bison gcc make libc6-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

RUN make clean && make && python run_tests.py

# Run the server as a normal user, not as root (safer for a public website)
RUN useradd --create-home vibe && chown -R vibe /app
USER vibe

# HOST=0.0.0.0: accept visitors from outside the container.
# PORT: Render sets it; 10000 is Render's default.
ENV HOST=0.0.0.0 \
    PORT=10000 \
    PYTHONUNBUFFERED=1
EXPOSE 10000

CMD ["python", "web/server.py"]
