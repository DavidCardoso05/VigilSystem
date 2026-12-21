#pragma once
// MQTT messages as the application sees them, with no Paho types. Protocol builds the
// OutMessages and reads the InMessages; IMessageTransport carries them. QoS is always 1.

#include <string>

namespace vigil {

// One message to publish. Protocol fills all three fields: the topic layout and which
// messages are retained are decided there only.
struct OutMessage {
    std::string topic;
    std::string payload;
    bool retained = false;
};

// One received message, with the two MQTT properties the command validation needs.
struct InMessage {
    std::string topic;
    std::string payload;
    bool retained = false;
    bool hasExpiry = false;   // the Message Expiry Interval property was present
};

}  // namespace vigil
