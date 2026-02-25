#pragma once

#include <JuceHeader.h>

struct SyncState
{
    struct TransportState
    {
        double bpm = 120.0;
        bool playing = false;
        bool countIn = false;
        double beatAnchor = 0.0;
        int64_t startTimeMsUtc = 0;
    };

    struct CursorPresence
    {
        int sharedCaret = 0;
        int sharedSelStart = 0;
        int sharedSelEnd = 0;
        int localCaret = 0;
        int localSelStart = 0;
        int localSelEnd = 0;
    };

    juce::String sharedText;
    juce::String localA;
    juce::String localB;
    juce::String chatInboxA;
    juce::String chatInboxB;
    juce::String revision;
    bool conflict = false;
    juce::String conflictMessage;
    CursorPresence cursorA;
    CursorPresence cursorB;
    TransportState transport;
};

class GoogleDocSyncClient
{
public:
    juce::Result sync(const juce::String& endpoint,
                      const juce::String& playerId,
                      const juce::String& sharedText,
                      const juce::String& localText,
                      const SyncState::CursorPresence& cursor,
                      bool sharedDirty,
                      bool localDirty,
                      bool chatDirty,
                      const juce::String& chatMessage,
                      bool transportDirty,
                      const SyncState::TransportState& transport,
                      const juce::String& knownRevision,
                      SyncState& outState) const;
};
