#include "Archipelago.h"
#include <atomic>
#include <cassert>
#include <iostream>
#include <thread>

bool parse_response(std::string, std::string &);
extern int ap_player_id;
extern std::map<int, AP_NetworkPlayer> map_players;

static void receive(std::string packet) {
    std::string response;
    parse_response(std::move(packet), response);
}

int main() {
    ap_player_id = 1;
    map_players[1] = {0, 1, "Tim", "Tim", "Test"};
    map_players[2] = {0, 2, "Other", "Tim", "Test"};
    receive(R"([
        {"cmd":"PrintJSON","type":"ItemSend","receiving":2,"item":{"player":1,"item":1,"flags":4}},
        {"cmd":"PrintJSON","type":"ItemSend","receiving":1,"item":{"player":2,"item":2}},
        {"cmd":"RoomUpdate","players":[{"slot":1,"alias":"Renamed"}]},
        {"cmd":"PrintJSON","data":[{"type":"player_id","text":"1"},{"text":" and "},
            {"type":"player_id","text":2},{"type":"player_id","text":"2x"},
            {"type":"player_id","text":"99999999999999999999"}]}
    ])");
    auto send = AP_TakeNextMessage();
    assert(send && send->type == AP_MessageType::ItemSend && send->itemFlags == 4);
    assert(static_cast<AP_ItemSendMessage *>(send.get())->sentByLocalPlayer);
    auto text = AP_TakeNextMessage();
    assert(text && text->text == "Renamed and Tim??");
    assert(text->playerNameSpans.at(1).first == 12);
    assert(!AP_IsMessagePending() && !AP_GetLatestMessage());

    // Exercise the producer/consumer boundary, including empty queue transitions.
    constexpr int count = 20000;
    std::atomic<bool> done{false};
    std::thread producer([&] {
        for (int i = 0; i < count; ++i) {
            receive(R"([{"cmd":"PrintJSON","type":"Chat","slot":2,"message":")"
                    + std::to_string(i) + R"("}])");
        }
        done = true;
    });
    int seen = 0;
    while (!done || AP_IsMessagePending()) {
        auto next = AP_TakeNextMessage();
        if (!next) {
            std::this_thread::yield();
            continue;
        }
        assert(next->type == AP_MessageType::Chat);
        assert(next->text == "Tim: " + std::to_string(seen));
        ++seen;
    }
    producer.join();
    assert(seen == count && !AP_TakeNextMessage());
    std::cout << "Player slots, aliases, and " << seen << " queued messages passed\n";
}
