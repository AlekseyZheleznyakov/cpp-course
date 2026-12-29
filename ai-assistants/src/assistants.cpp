#include <algorithm>

#include "assistants.hpp"

const std::string& Assistant::name() const {
    return assistantName;
}

const std::string& Assistant::version() const {
    return assistantVersion;
}

std::string Assistant::type() const {
    return "Assistant";
}

std::vector<std::string> Assistant::features() const {
    return {};
}

bool Assistant::supports(const std::string& feature) const {
    std::vector<std::string> featrs = features();
    return std::find(featrs.begin(), featrs.end(), feature) != featrs.end();
}

std::string Assistant::info() const {
    return type() + " " + name() + " v" + version();
}

std::string TextAssistant::type() const {
    return "TextAssistant";
}

std::vector<std::string> TextAssistant::features() const {
    return {"text"};
}

std::string TextAssistant::processText(const std::string& text) const {
    return "text: " + text;
}

std::string VoiceAssistant::type() const {
    return "VoiceAssistant";
}

std::vector<std::string> VoiceAssistant::features() const {
    return {"voice"};
}

std::string VoiceAssistant::processVoice(const std::string& voice) const {
    return "voice: " + voice;
}

std::string VisionAssistant::type() const {
    return "VisionAssistant";
}

std::vector<std::string> VisionAssistant::features() const {
    return {"image"};
}

std::string VisionAssistant::processImage(const std::string& image) const {
    return "image: " + image;
}

std::string ChatBot::type() const {
    return "ChatBot";
}

std::string ChatBot::reply(const std::string& input) const {
    return "chat reply: " + input;
}

std::string VoiceBot::type() const {
    return "VoiceBot";
}

std::string VoiceBot::reply(const std::string& input) const {
    return "voice reply: " + input;
}

std::string ImageBot::type() const {
    return "ImageBot";
}

std::string ImageBot::reply(const std::string& input) const {
    return "image reply: " + input;
}

std::string MultiModalBot::type() const {
    return "MultiModalBot";
}

std::vector<std::string> MultiModalBot::features() const {
    return {"text", "voice", "image"};
}

std::string MultiModalBot::reply(const std::string& input) const {
    return "multimodal reply: " + input;
}
