#include <iostream>
#include <vector>

class Assistant {
  public:
    Assistant(std::string name, std::string version)
        : assistantName(name), assistantVersion(version) {}
    virtual ~Assistant() = default;

    const std::string& name() const;
    const std::string& version() const;
    virtual std::string type() const;
    virtual std::vector<std::string> features() const;
    bool supports(const std::string& feature) const;
    virtual std::string info() const;

  private:
    std::string assistantName;
    std::string assistantVersion;
};

class TextAssistant : virtual public Assistant {
  public:
    TextAssistant(std::string name, std::string version) : Assistant(name, version) {}

    std::string type() const override;
    std::vector<std::string> features() const override;
    std::string processText(const std::string& text) const;
};

class VoiceAssistant : virtual public Assistant {
  public:
    VoiceAssistant(std::string name, std::string version) : Assistant(name, version) {}

    std::string type() const override;
    std::vector<std::string> features() const override;
    std::string processVoice(const std::string& voice) const;
};

class VisionAssistant : virtual public Assistant {
  public:
    VisionAssistant(std::string name, std::string version) : Assistant(name, version) {}

    std::string type() const override;
    std::vector<std::string> features() const override;
    std::string processImage(const std::string& image) const;
};

class ChatBot : public TextAssistant {
  public:
    ChatBot(std::string name, std::string version)
        : Assistant(name, version), TextAssistant(name, version) {}

    std::string type() const override;
    std::string reply(const std::string& input) const;
};

class VoiceBot : public VoiceAssistant {
  public:
    VoiceBot(std::string name, std::string version)
        : Assistant(name, version), VoiceAssistant(name, version) {}

    std::string type() const override;
    std::string reply(const std::string& input) const;
};

class ImageBot : public VisionAssistant {
  public:
    ImageBot(std::string name, std::string version)
        : Assistant(name, version), VisionAssistant(name, version) {}

    std::string type() const override;
    std::string reply(const std::string& input) const;
};

class MultiModalBot : public TextAssistant, public VoiceAssistant, public VisionAssistant {
  public:
    MultiModalBot(std::string name, std::string version)
        : Assistant(name, version), TextAssistant(name, version), VoiceAssistant(name, version),
          VisionAssistant(name, version) {}

    std::string type() const override;
    virtual std::vector<std::string> features() const override;
    std::string reply(const std::string& input) const;
};
