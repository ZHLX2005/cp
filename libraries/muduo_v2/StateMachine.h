#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>
#include <iostream>

namespace muduo {

class StateMachine {
public:
    using StateHandler = std::function<void()>;
    using TransitionFunc = std::function<bool()>;

    StateMachine() = default;
    virtual ~StateMachine() = default;

    void addState(const std::string& name, StateHandler handler) {
        states_[name] = std::move(handler);
    }

    void addTransition(const std::string& from, const std::string& to, TransitionFunc guard = nullptr) {
        transitions_[{from, to}] = std::move(guard);
    }

    bool setState(const std::string& newState) {
        auto it = states_.find(newState);
        if (it == states_.end()) {
            return false;
        }

        if (!currentState_.empty()) {
            auto transKey = std::make_pair(currentState_, newState);
            auto itTrans = transitions_.find(transKey);
            if (itTrans != transitions_.end()) {
                if (itTrans->second && !itTrans->second()) {
                    return false;
                }
            }
        }

        currentState_ = newState;
        return true;
    }

    void execute() {
        auto it = states_.find(currentState_);
        if (it != states_.end() && it->second) {
            it->second();
        }
    }

    const std::string& currentState() const { return currentState_; }
    bool hasState(const std::string& name) const { return states_.count(name) > 0; }

    std::vector<std::string> getPossibleTransitions() const {
        std::vector<std::string> result;
        for (const auto& trans : transitions_) {
            if (trans.first.first == currentState_) {
                result.push_back(trans.first.second);
            }
        }
        return result;
    }

protected:
    std::string currentState_;
    std::map<std::string, StateHandler> states_;
    std::map<std::pair<std::string, std::string>, TransitionFunc> transitions_;
};

// Example: TCP Connection State Machine
class TcpConnectionStateMachine : public StateMachine {
public:
    TcpConnectionStateMachine() {
        addState("CLOSED", [this]() { onClosed(); });
        addState("LISTEN", [this]() { onListen(); });
        addState("SYN_SENT", [this]() { onSynSent(); });
        addState("SYN_RECEIVED", [this]() { onSynReceived(); });
        addState("ESTABLISHED", [this]() { onEstablished(); });
        addState("FIN_WAIT_1", [this]() { onFinWait1(); });
        addState("FIN_WAIT_2", [this]() { onFinWait2(); });
        addState("CLOSING", [this]() { onClosing(); });
        addState("TIME_WAIT", [this]() { onTimeWait(); });

        addTransition("CLOSED", "LISTEN", nullptr);
        addTransition("CLOSED", "SYN_SENT", nullptr);
        addTransition("LISTEN", "SYN_RECEIVED", nullptr);
        addTransition("SYN_SENT", "SYN_RECEIVED", nullptr);
        addTransition("SYN_RECEIVED", "ESTABLISHED", nullptr);
        addTransition("ESTABLISHED", "FIN_WAIT_1", nullptr);
        addTransition("FIN_WAIT_1", "FIN_WAIT_2", nullptr);
        addTransition("FIN_WAIT_1", "CLOSING", nullptr);
        addTransition("FIN_WAIT_2", "TIME_WAIT", nullptr);
        addTransition("CLOSING", "TIME_WAIT", nullptr);

        setState("CLOSED");
    }

    void onClosed() { std::cout << "State: CLOSED\n"; }
    void onListen() { std::cout << "State: LISTEN\n"; }
    void onSynSent() { std::cout << "State: SYN_SENT\n"; }
    void onSynReceived() { std::cout << "State: SYN_RECEIVED\n"; }
    void onEstablished() { std::cout << "State: ESTABLISHED\n"; }
    void onFinWait1() { std::cout << "State: FIN_WAIT_1\n"; }
    void onFinWait2() { std::cout << "State: FIN_WAIT_2\n"; }
    void onClosing() { std::cout << "State: CLOSING\n"; }
    void onTimeWait() { std::cout << "State: TIME_WAIT\n"; }

    void setReceivedSyn() { hasReceivedSyn_ = true; }
    void setReceivedAck() { hasReceivedAck_ = true; }
    void setSentFin() { hasSentFin_ = true; }
    void reset() {
        hasReceivedSyn_ = false;
        hasReceivedAck_ = false;
        hasSentFin_ = false;
    }

private:
    bool hasReceivedSyn_ = false;
    bool hasReceivedAck_ = false;
    bool hasSentFin_ = false;
};

} // namespace muduo
