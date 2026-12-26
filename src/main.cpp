#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <chrono>
#include <string>

#if defined(__ANDROID__)
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
#endif

using namespace geode::prelude;

class $modify(BandPulsePlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* label = nullptr;
        int latestBpm = -1;
        std::string input;
#if defined(__ANDROID__)
        int socketFd = -1;
#endif
        std::chrono::steady_clock::time_point nextConnect{};
        std::string shownText;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto* fields = m_fields.self();

#if defined(__ANDROID__)
        pollBandPulse(fields);
#else
        fields->latestBpm = -1;
#endif

        if (!fields->label) {
            fields->label = CCLabelBMFont::create("-- BPM", "bigFont.fnt");
            if (fields->label) {
                fields->label->setScale(0.45f);
                fields->label->setAnchorPoint({1.f, 0.5f});
                fields->label->setPosition({CCDirector::sharedDirector()->getWinSize().width - 14.f,
                                            CCDirector::sharedDirector()->getWinSize().height - 24.f});
                this->addChild(fields->label, 9999);
            }
        }

        if (fields->label) {
#if defined(__ANDROID__)
            std::string text = fields->latestBpm >= 0
                ? std::to_string(fields->latestBpm) + " BPM"
                : "-- BPM";
#else
            std::string text = "ANDROID ONLY";
#endif
            if (text != fields->shownText) {
                fields->shownText = text;
                fields->label->setString(text.c_str());
            }
        }
    }

#if defined(__ANDROID__)
    static void closeSocket(Fields* fields) {
        if (fields->socketFd >= 0) {
            ::close(fields->socketFd);
            fields->socketFd = -1;
        }
    }

    static void tryConnect(Fields* fields) {
        auto now = std::chrono::steady_clock::now();
        if (fields->socketFd >= 0 || now < fields->nextConnect) return;
        fields->nextConnect = now + std::chrono::seconds(2);

        int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
        if (fd < 0) return;

        sockaddr_un address{};
        address.sun_family = AF_UNIX;
        constexpr char socketName[] = "bandpulse";
        address.sun_path[0] = '\0';
        std::memcpy(address.sun_path + 1, socketName, sizeof(socketName) - 1);
        socklen_t addressLength = static_cast<socklen_t>(
            offsetof(sockaddr_un, sun_path) + 1 + sizeof(socketName) - 1
        );

        if (::connect(fd, reinterpret_cast<sockaddr*>(&address), addressLength) != 0) {
            ::close(fd);
            return;
        }
        int flags = fcntl(fd, F_GETFL, 0);
        if (flags >= 0) fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        fields->socketFd = fd;
    }

    static void parseLines(Fields* fields) {
        size_t newline = 0;
        while ((newline = fields->input.find('\n')) != std::string::npos) {
            std::string line = fields->input.substr(0, newline);
            fields->input.erase(0, newline + 1);
            constexpr char prefix[] = "BPM=";
            if (line.rfind(prefix, 0) == 0) {
                try {
                    int value = std::stoi(line.substr(sizeof(prefix) - 1));
                    if (value >= 25 && value <= 240) fields->latestBpm = value;
                } catch (...) {}
            }
        }
        if (fields->input.size() > 128) fields->input.clear();
    }

    static void pollBandPulse(Fields* fields) {
        tryConnect(fields);
        if (fields->socketFd < 0) return;

        char buffer[128];
        ssize_t count = ::recv(fields->socketFd, buffer, sizeof(buffer), 0);
        if (count > 0) {
            fields->input.append(buffer, static_cast<size_t>(count));
            parseLines(fields);
        } else if (count == 0) {
            closeSocket(fields);
        } else if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
            closeSocket(fields);
        }
    }
#endif
};
