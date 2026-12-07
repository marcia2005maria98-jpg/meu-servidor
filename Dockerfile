FROM gcc:latest
WORKDIR /app
COPY . .
RUN g++ -o servidor Aimbot.c -pthread
CMD ["./servidor"]
