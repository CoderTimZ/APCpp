// Run against libAPCpp to exercise the real response parser and bounce writer.
#include "Archipelago.h"
#include <atomic>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

bool parse_response(std::string msg, std::string &request);

static thread_local const std::string *expectedData = nullptr;

int main() {
    std::cerr << "Starting concurrent JSON regression\n";
    constexpr int threadCount = 8;
    constexpr int iterations = 2000;
    std::atomic<int> ready{0};
    std::atomic<int> received{0};
    std::atomic<bool> start{false};
    AP_RegisterBouncedCallback([&](AP_Bounce bounce) {
        if (expectedData == nullptr || bounce.data != *expectedData) {
            std::cerr << "JSON data corrupted during concurrent response processing\n";
            std::abort();
        }
        received++;
    });
    std::vector<std::thread> threads;
    for (int id = 0; id < threadCount; id++) {
        threads.emplace_back([&, id] {
            ready++;
            while (!start.load()) std::this_thread::yield();
            for (int iteration = 0; iteration < iterations; iteration++) {
                const std::string data = "{\"id\":" + std::to_string(id)
                    + ",\"iteration\":" + std::to_string(iteration)
                    + ",\"nested\":[{\"payload\":\"" + std::string(512, 'a' + id)
                    + "\"},[1,2,3],null,true]}\n";
                std::string response;
                expectedData = &data;
                parse_response("[{\"cmd\":\"Bounced\",\"data\":" + data + "}]", response);
                expectedData = nullptr;
            }
        });
    }
    while (ready.load() != threadCount) std::this_thread::yield();
    start = true;
    for (auto &thread : threads) thread.join();
    AP_RegisterBouncedCallback({});
    if (received != threadCount * iterations) return 1;
    std::cout << "Passed " << received << " concurrent JSON parse/serialize round trips\n";
}
