#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <csignal>
#include <cstring>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

static std::optional<size_t> parse_content_length(const std::string& headers) {
    // ищем "Content-Length: N"
    const std::string key = "Content-Length:";
    auto pos = headers.find(key);
    if (pos == std::string::npos) return std::nullopt;

    pos += key.size();
    while (pos < headers.size() && (headers[pos] == ' ' || headers[pos] == '\t')) pos++;

    size_t end = pos;
    while (end < headers.size() && std::isdigit(static_cast<unsigned char>(headers[end]))) end++;

    if (end == pos) return std::nullopt;
    return static_cast<size_t>(std::stoul(headers.substr(pos, end - pos)));
}

static bool send_all(int fd, const std::string& data) {
    const char* p = data.data();
    size_t left = data.size();
    while (left > 0) {
        ssize_t sent = ::send(fd, p, left, 0);
        if (sent <= 0) return false;
        p += sent;
        left -= static_cast<size_t>(sent);
    }
    return true;
}

static std::optional<std::string> read_http_request(int fd) {
    std::string buf;
    buf.reserve(8192);

    // 1) читаем до конца заголовков \r\n\r\n
    const std::string sep = "\r\n\r\n";
    while (buf.find(sep) == std::string::npos) {
        char tmp[4096];
        ssize_t n = ::recv(fd, tmp, sizeof(tmp), 0);
        if (n <= 0) return std::nullopt;
        buf.append(tmp, tmp + n);

        // простая защита от бесконечного запроса
        if (buf.size() > 1024 * 1024) return std::nullopt;
    }

    // 2) если есть body — дочитываем по Content-Length
    size_t headers_end = buf.find(sep) + sep.size();
    std::string headers = buf.substr(0, headers_end);

    auto cl = parse_content_length(headers);
    if (!cl.has_value()) return buf; // body нет (GET и т.п.)

    size_t body_len = cl.value();
    size_t already = buf.size() - headers_end;
    while (already < body_len) {
        char tmp[4096];
        ssize_t n = ::recv(fd, tmp, sizeof(tmp), 0);
        if (n <= 0) return std::nullopt;
        buf.append(tmp, tmp + n);
        already += static_cast<size_t>(n);

        if (buf.size() > 1024 * 1024) return std::nullopt;
    }

    return buf;
}

int main(int argc, char** argv) {
    // чтобы процесс не падал на send() в закрытый сокет
    std::signal(SIGPIPE, SIG_IGN);

    int port = 8080;
    if (argc >= 2) {
        port = std::stoi(argv[1]);
    }

    int server_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "socket() failed: " << std::strerror(errno) << "\n";
        return 1;
    }

    int yes = 1;
    ::setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    addr.sin_addr.s_addr = htonl(INADDR_ANY); // важно: слушаем 0.0.0.0 (видно извне контейнера)

    if (::bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "bind() failed: " << std::strerror(errno) << "\n";
        ::close(server_fd);
        return 1;
    }

    if (::listen(server_fd, 64) < 0) {
        std::cerr << "listen() failed: " << std::strerror(errno) << "\n";
        ::close(server_fd);
        return 1;
    }

    std::cout << "echo_server listening on 0.0.0.0:" << port << "\n";

    while (true) {
        sockaddr_in client{};
        socklen_t len = sizeof(client);
        int client_fd = ::accept(server_fd, reinterpret_cast<sockaddr*>(&client), &len);
        if (client_fd < 0) {
            std::cerr << "accept() failed: " << std::strerror(errno) << "\n";
            continue;
        }

        auto req = read_http_request(client_fd);
        if (!req.has_value()) {
            ::close(client_fd);
            continue;
        }

        // Echo: возвращаем то, что пришло (request line + headers + body)
        const std::string& body = req.value();

        std::ostringstream resp;
        resp << "HTTP/1.1 200 OK\r\n";
        resp << "Content-Type: text/plain; charset=utf-8\r\n";
        resp << "Connection: close\r\n";
        resp << "Content-Length: " << body.size() << "\r\n";
        resp << "\r\n";
        resp << body;

        (void)send_all(client_fd, resp.str());
        ::close(client_fd);
    }

    ::close(server_fd);
    return 0;
}
