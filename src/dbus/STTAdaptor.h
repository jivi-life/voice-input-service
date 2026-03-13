#pragma once

#include <sdbus-c++/sdbus-c++.h>
#include <string>

namespace com::jivi {

class STT_adaptor
{
public:
    static constexpr const char* INTERFACE_NAME = "com.jivi.VoiceInputService";

    explicit STT_adaptor(sdbus::IObject& object)
        : m_object(object)
    {
        registerAdaptor();
    }

    STT_adaptor(const STT_adaptor&) = delete;
    STT_adaptor& operator=(const STT_adaptor&) = delete;
    STT_adaptor(STT_adaptor&&) = delete;
    STT_adaptor& operator=(STT_adaptor&&) = delete;

    ~STT_adaptor() = default;

    void emitTranscriptionResult(const std::string& text)
    {
        m_object.emitSignal("TranscriptionResult").onInterface(INTERFACE_NAME).withArguments(text);
    }

private:
    void registerAdaptor()
    {
        m_object.addVTable(
            sdbus::registerSignal("TranscriptionResult").withParameters<std::string>("text")
        ).forInterface(INTERFACE_NAME);
    }

private:
    sdbus::IObject& m_object;
};

} // namespace com::jivi
