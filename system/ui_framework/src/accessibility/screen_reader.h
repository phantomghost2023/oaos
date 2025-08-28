#ifndef OAOS_SCREEN_READER_H
#define OAOS_SCREEN_READER_H

#include <string>
#include <queue>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>

namespace oaos {
namespace ui {

class ScreenReader {
public:
    ScreenReader();
    ~ScreenReader();

    int initialize();
    void cleanup();
    
    void start();
    void stop();
    bool isRunning() const;
    
    void speak(const std::string& text, int priority = 0);
    void stopSpeaking();
    void pauseSpeaking();
    void resumeSpeaking();
    
    // Voice settings
    void setVoiceRate(float rate);
    float getVoiceRate() const;
    void setVoicePitch(float pitch);
    float getVoicePitch() const;
    void setVoiceVolume(float volume);
    float getVoiceVolume() const;
    
    // Language settings
    void setLanguage(const std::string& language);
    std::string getLanguage() const;

private:
    struct SpeechItem {
        std::string text;
        int priority;
        uint64_t timestamp;
        
        bool operator<(const SpeechItem& other) const {
            // Higher priority items come first
            if (priority != other.priority) {
                return priority < other.priority;
            }
            // Earlier items come first for same priority
            return timestamp > other.timestamp;
        }
    };

    struct ScreenReaderData;
    std::unique_ptr<ScreenReaderData> data_;
    
    void speechWorkerThread();
    void processSpeechQueue();
    int initializeTTS();
    void cleanupTTS();
    void speakText(const std::string& text);
};

} // namespace ui
} // namespace oaos

#endif // OAOS_SCREEN_READER_H