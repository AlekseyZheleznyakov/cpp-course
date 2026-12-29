#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <concepts>
#include <string>
#include <type_traits>
#include <vector>

#include "assistants.hpp"

namespace {

std::vector<std::string> sorted_features(const Assistant& assistant) {
    auto result = assistant.features();
    std::sort(result.begin(), result.end());
    return result;
}

template <class T>
concept HasReply = requires(const T& value, const std::string& input) {
    { value.reply(input) } -> std::same_as<std::string>;
};

} // namespace

TEST_CASE("public interface has the expected inheritance shape") {
    STATIC_REQUIRE(std::is_polymorphic_v<Assistant>);
    STATIC_REQUIRE(std::has_virtual_destructor_v<Assistant>);

    STATIC_REQUIRE(std::is_base_of_v<Assistant, TextAssistant>);
    STATIC_REQUIRE(std::is_base_of_v<Assistant, VoiceAssistant>);
    STATIC_REQUIRE(std::is_base_of_v<Assistant, VisionAssistant>);

    STATIC_REQUIRE(std::is_base_of_v<TextAssistant, ChatBot>);
    STATIC_REQUIRE(std::is_base_of_v<VoiceAssistant, VoiceBot>);
    STATIC_REQUIRE(std::is_base_of_v<VisionAssistant, ImageBot>);

    STATIC_REQUIRE(std::is_base_of_v<TextAssistant, MultiModalBot>);
    STATIC_REQUIRE(std::is_base_of_v<VoiceAssistant, MultiModalBot>);
    STATIC_REQUIRE(std::is_base_of_v<VisionAssistant, MultiModalBot>);

    STATIC_REQUIRE_FALSE(HasReply<Assistant>);
    STATIC_REQUIRE_FALSE(HasReply<TextAssistant>);
    STATIC_REQUIRE_FALSE(HasReply<VoiceAssistant>);
    STATIC_REQUIRE_FALSE(HasReply<VisionAssistant>);
    STATIC_REQUIRE(HasReply<ChatBot>);
    STATIC_REQUIRE(HasReply<VoiceBot>);
    STATIC_REQUIRE(HasReply<ImageBot>);
    STATIC_REQUIRE(HasReply<MultiModalBot>);
}

TEST_CASE("public methods have the expected return types") {
    STATIC_REQUIRE(
        std::is_same_v<decltype(std::declval<const Assistant&>().name()), const std::string&>);
    STATIC_REQUIRE(
        std::is_same_v<decltype(std::declval<const Assistant&>().version()), const std::string&>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const Assistant&>().type()), std::string>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const Assistant&>().features()),
                                  std::vector<std::string>>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const Assistant&>().supports(
                                      std::declval<const std::string&>())),
                                  bool>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const TextAssistant&>().processText(
                                      std::declval<const std::string&>())),
                                  std::string>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const VoiceAssistant&>().processVoice(
                                      std::declval<const std::string&>())),
                                  std::string>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const VisionAssistant&>().processImage(
                                      std::declval<const std::string&>())),
                                  std::string>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const ChatBot&>().reply(
                                      std::declval<const std::string&>())),
                                  std::string>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const VoiceBot&>().reply(
                                      std::declval<const std::string&>())),
                                  std::string>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const ImageBot&>().reply(
                                      std::declval<const std::string&>())),
                                  std::string>);
    STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const MultiModalBot&>().reply(
                                      std::declval<const std::string&>())),
                                  std::string>);
}

TEST_CASE("assistant stores name, version and info") {
    const Assistant assistant("Base", "0.1");

    REQUIRE(assistant.name() == "Base");
    REQUIRE(assistant.version() == "0.1");
    REQUIRE(assistant.type() == "Assistant");
    REQUIRE(assistant.features().empty());
    REQUIRE_FALSE(assistant.supports("text"));
    REQUIRE(assistant.info() == "Assistant Base v0.1");
}

TEST_CASE("text, voice and vision assistants process their feature") {
    const TextAssistant text("Texty", "1.0");
    const VoiceAssistant voice("Echo", "2.0");
    const VisionAssistant vision("Lens", "3.0");

    REQUIRE(text.name() == "Texty");
    REQUIRE(text.version() == "1.0");
    REQUIRE(text.type() == "TextAssistant");
    REQUIRE(text.features() == std::vector<std::string>{"text"});
    REQUIRE(text.supports("text"));
    REQUIRE_FALSE(text.supports("voice"));
    REQUIRE(text.processText("hello") == "text: hello");
    REQUIRE(text.processText("") == "text: ");

    REQUIRE(voice.name() == "Echo");
    REQUIRE(voice.version() == "2.0");
    REQUIRE(voice.type() == "VoiceAssistant");
    REQUIRE(voice.features() == std::vector<std::string>{"voice"});
    REQUIRE(voice.supports("voice"));
    REQUIRE_FALSE(voice.supports("image"));
    REQUIRE(voice.processVoice("voice.wav") == "voice: voice.wav");
    REQUIRE(voice.processVoice("") == "voice: ");

    REQUIRE(vision.name() == "Lens");
    REQUIRE(vision.version() == "3.0");
    REQUIRE(vision.type() == "VisionAssistant");
    REQUIRE(vision.features() == std::vector<std::string>{"image"});
    REQUIRE(vision.supports("image"));
    REQUIRE_FALSE(vision.supports("text"));
    REQUIRE(vision.processImage("cat.png") == "image: cat.png");
    REQUIRE(vision.processImage("") == "image: ");
}

TEST_CASE("single-mode bots inherit the expected feature") {
    const ChatBot chat("Chatty", "1.2");
    const VoiceBot voice("Speaker", "2.4");
    const ImageBot image("Painter", "3.6");

    REQUIRE(chat.name() == "Chatty");
    REQUIRE(chat.version() == "1.2");
    REQUIRE(chat.type() == "ChatBot");
    REQUIRE(chat.features() == std::vector<std::string>{"text"});
    REQUIRE(chat.supports("text"));
    REQUIRE_FALSE(chat.supports("voice"));
    REQUIRE(chat.processText("ping") == "text: ping");
    REQUIRE(chat.reply("ping") == "chat reply: ping");
    REQUIRE(chat.info() == "ChatBot Chatty v1.2");

    REQUIRE(voice.name() == "Speaker");
    REQUIRE(voice.version() == "2.4");
    REQUIRE(voice.type() == "VoiceBot");
    REQUIRE(voice.features() == std::vector<std::string>{"voice"});
    REQUIRE_FALSE(voice.supports("text"));
    REQUIRE(voice.supports("voice"));
    REQUIRE(voice.processVoice("sample.ogg") == "voice: sample.ogg");
    REQUIRE(voice.reply("sample.ogg") == "voice reply: sample.ogg");
    REQUIRE(voice.info() == "VoiceBot Speaker v2.4");

    REQUIRE(image.name() == "Painter");
    REQUIRE(image.version() == "3.6");
    REQUIRE(image.type() == "ImageBot");
    REQUIRE(image.features() == std::vector<std::string>{"image"});
    REQUIRE(image.supports("image"));
    REQUIRE_FALSE(image.supports("voice"));
    REQUIRE(image.processImage("input.jpg") == "image: input.jpg");
    REQUIRE(image.reply("input.jpg") == "image reply: input.jpg");
    REQUIRE(image.info() == "ImageBot Painter v3.6");
}

TEST_CASE("multimodal bot processes every feature") {
    MultiModalBot bot("Nova", "1.0");

    REQUIRE(bot.name() == "Nova");
    REQUIRE(bot.version() == "1.0");
    REQUIRE(bot.type() == "MultiModalBot");
    REQUIRE(sorted_features(bot) == std::vector<std::string>{"image", "text", "voice"});
    REQUIRE(bot.supports("text"));
    REQUIRE(bot.supports("voice"));
    REQUIRE(bot.supports("image"));
    REQUIRE_FALSE(bot.supports("video"));
    REQUIRE(bot.processText("hello") == "text: hello");
    REQUIRE(bot.processVoice("voice.wav") == "voice: voice.wav");
    REQUIRE(bot.processImage("cat.png") == "image: cat.png");
    REQUIRE(bot.reply("hello") == "multimodal reply: hello");
    REQUIRE(bot.info() == "MultiModalBot Nova v1.0");
}

TEST_CASE("info is dispatched polymorphically through Assistant") {
    ChatBot chat("Ada", "1.0");
    VoiceBot voice("Bob", "2.0");
    ImageBot image("Clara", "3.0");
    MultiModalBot multimodal("Dora", "4.0");

    const Assistant& chat_base = chat;
    const Assistant& voice_base = voice;
    const Assistant& image_base = image;
    const Assistant& multimodal_base = multimodal;

    REQUIRE(chat_base.info() == "ChatBot Ada v1.0");
    REQUIRE(voice_base.info() == "VoiceBot Bob v2.0");
    REQUIRE(image_base.info() == "ImageBot Clara v3.0");
    REQUIRE(multimodal_base.info() == "MultiModalBot Dora v4.0");

    REQUIRE(chat_base.type() == "ChatBot");
    REQUIRE(voice_base.type() == "VoiceBot");
    REQUIRE(image_base.type() == "ImageBot");
    REQUIRE(multimodal_base.type() == "MultiModalBot");

    REQUIRE(chat_base.features() == std::vector<std::string>{"text"});
    REQUIRE(voice_base.features() == std::vector<std::string>{"voice"});
    REQUIRE(image_base.features() == std::vector<std::string>{"image"});
    REQUIRE(sorted_features(multimodal_base) == std::vector<std::string>{"image", "text", "voice"});
}

TEST_CASE("multimodal bot has exactly one Assistant base subobject") {
    MultiModalBot bot("Nova", "1.0");

    const auto* text_path = static_cast<const Assistant*>(static_cast<const TextAssistant*>(&bot));
    const auto* voice_path =
        static_cast<const Assistant*>(static_cast<const VoiceAssistant*>(&bot));
    const auto* vision_path =
        static_cast<const Assistant*>(static_cast<const VisionAssistant*>(&bot));
    const auto* direct_path = static_cast<const Assistant*>(&bot);

    REQUIRE(text_path == voice_path);
    REQUIRE(text_path == vision_path);
    REQUIRE(text_path == direct_path);

    REQUIRE(text_path->name() == "Nova");
    REQUIRE(voice_path->version() == "1.0");
    REQUIRE(vision_path->info() == "MultiModalBot Nova v1.0");
}

TEST_CASE("different objects keep their own Assistant state") {
    ChatBot first("Nova", "1.0");
    MultiModalBot second("Bob", "2.0");

    const Assistant& first_base = first;
    const Assistant& second_base = second;

    REQUIRE(first_base.name() == "Nova");
    REQUIRE(first_base.version() == "1.0");
    REQUIRE(first_base.info() == "ChatBot Nova v1.0");

    REQUIRE(second_base.name() == "Bob");
    REQUIRE(second_base.version() == "2.0");
    REQUIRE(second_base.info() == "MultiModalBot Bob v2.0");
}
