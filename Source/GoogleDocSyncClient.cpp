#include "GoogleDocSyncClient.h"

namespace
{
juce::String getStringProperty(const juce::var& source, const juce::String& key)
{
    if (const auto* object = source.getDynamicObject())
        return object->getProperty(juce::Identifier(key)).toString();

    return {};
}

bool getBoolProperty(const juce::var& source, const juce::String& key, bool fallback)
{
    if (const auto* object = source.getDynamicObject())
    {
        const auto value = object->getProperty(juce::Identifier(key));
        if (value.isBool())
            return static_cast<bool>(value);

        if (value.isString())
            return value.toString().equalsIgnoreCase("true");
    }

    return fallback;
}

int getIntProperty(const juce::var& source, const juce::String& key, int fallback)
{
    if (const auto* object = source.getDynamicObject())
    {
        const auto value = object->getProperty(juce::Identifier(key));
        if (value.isInt() || value.isInt64())
            return static_cast<int>(value);
        if (value.isDouble())
            return static_cast<int>(static_cast<double>(value));
        if (value.isString())
            return value.toString().getIntValue();
    }
    return fallback;
}

double getDoubleProperty(const juce::var& source, const juce::String& key, double fallback)
{
    if (const auto* object = source.getDynamicObject())
    {
        const auto value = object->getProperty(juce::Identifier(key));
        if (value.isDouble() || value.isInt() || value.isInt64())
            return static_cast<double>(value);
        if (value.isString())
            return value.toString().getDoubleValue();
    }
    return fallback;
}

juce::var getObjectProperty(const juce::var& source, const juce::String& key)
{
    if (const auto* object = source.getDynamicObject())
        return object->getProperty(juce::Identifier(key));
    return {};
}

juce::var makeCursorObject(const SyncState::CursorPresence& cursor)
{
    juce::DynamicObject::Ptr object = new juce::DynamicObject();
    object->setProperty("sharedCaret", cursor.sharedCaret);
    object->setProperty("sharedSelStart", cursor.sharedSelStart);
    object->setProperty("sharedSelEnd", cursor.sharedSelEnd);
    object->setProperty("localCaret", cursor.localCaret);
    object->setProperty("localSelStart", cursor.localSelStart);
    object->setProperty("localSelEnd", cursor.localSelEnd);
    return juce::var(object);
}

juce::var makeTransportObject(const SyncState::TransportState& transport)
{
    juce::DynamicObject::Ptr object = new juce::DynamicObject();
    object->setProperty("bpm", transport.bpm);
    object->setProperty("playing", transport.playing);
    object->setProperty("countIn", transport.countIn);
    object->setProperty("beatAnchor", transport.beatAnchor);
    object->setProperty("startTimeMsUtc", static_cast<juce::int64>(transport.startTimeMsUtc));
    return juce::var(object);
}

SyncState::CursorPresence parseCursorObject(const juce::var& source)
{
    SyncState::CursorPresence cursor;
    cursor.sharedCaret = getIntProperty(source, "sharedCaret", 0);
    cursor.sharedSelStart = getIntProperty(source, "sharedSelStart", cursor.sharedCaret);
    cursor.sharedSelEnd = getIntProperty(source, "sharedSelEnd", cursor.sharedCaret);
    cursor.localCaret = getIntProperty(source, "localCaret", 0);
    cursor.localSelStart = getIntProperty(source, "localSelStart", cursor.localCaret);
    cursor.localSelEnd = getIntProperty(source, "localSelEnd", cursor.localCaret);
    return cursor;
}

SyncState::TransportState parseTransportObject(const juce::var& source)
{
    SyncState::TransportState transport;

    if (const auto* object = source.getDynamicObject())
    {
        const auto bpmValue = object->getProperty(juce::Identifier("bpm"));
        if (bpmValue.isDouble() || bpmValue.isInt() || bpmValue.isInt64())
            transport.bpm = static_cast<double>(bpmValue);
        else if (bpmValue.isString())
            transport.bpm = bpmValue.toString().getDoubleValue();
    }

    transport.bpm = juce::jlimit(20.0, 300.0, transport.bpm);
    transport.playing = getBoolProperty(source, "playing", false);
    transport.countIn = getBoolProperty(source, "countIn", false);
    transport.beatAnchor = juce::jmax(0.0, getDoubleProperty(source, "beatAnchor", 0.0));
    if (const auto* object = source.getDynamicObject())
    {
        const auto startMs = object->getProperty(juce::Identifier("startTimeMsUtc"));
        if (startMs.isInt64() || startMs.isInt())
            transport.startTimeMsUtc = static_cast<int64_t>(startMs);
        else if (startMs.isDouble())
            transport.startTimeMsUtc = static_cast<int64_t>(static_cast<double>(startMs));
        else if (startMs.isString())
            transport.startTimeMsUtc = startMs.toString().getLargeIntValue();
    }
    return transport;
}
} // namespace

juce::Result GoogleDocSyncClient::sync(const juce::String& endpoint,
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
                                       SyncState& outState) const
{
    if (endpoint.isEmpty())
        return juce::Result::fail("Missing sync endpoint URL");

    juce::DynamicObject::Ptr payloadObject = new juce::DynamicObject();
    payloadObject->setProperty("action", "sync");
    payloadObject->setProperty("playerId", playerId);
    payloadObject->setProperty("sharedText", sharedText);
    payloadObject->setProperty("localText", localText);
    payloadObject->setProperty("cursor", makeCursorObject(cursor));
    payloadObject->setProperty("sharedDirty", sharedDirty);
    payloadObject->setProperty("localDirty", localDirty);
    payloadObject->setProperty("chatDirty", chatDirty);
    payloadObject->setProperty("chatMessage", chatMessage);
    payloadObject->setProperty("transportDirty", transportDirty);
    payloadObject->setProperty("transport", makeTransportObject(transport));
    payloadObject->setProperty("knownRevision", knownRevision);

    const auto payload = juce::JSON::toString(juce::var(payloadObject));

    int statusCode = 0;
    const auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                             .withHttpRequestCmd("POST")
                             .withExtraHeaders("Content-Type: application/json\r\n")
                             .withStatusCode(&statusCode)
                             .withConnectionTimeoutMs(4000);

    auto stream = juce::URL(endpoint).withPOSTData(payload).createInputStream(options);

    if (stream == nullptr)
        return juce::Result::fail("Could not reach Google Doc bridge endpoint");

    const auto responseBody = stream->readEntireStreamAsString();

    if (statusCode < 200 || statusCode >= 300)
        return juce::Result::fail("Bridge request failed with HTTP " + juce::String(statusCode));

    juce::var parsed;
    if (const auto parseResult = juce::JSON::parse(responseBody, parsed); parseResult.failed())
        return juce::Result::fail("Invalid JSON response: " + parseResult.getErrorMessage());

    if (!getBoolProperty(parsed, "ok", false))
        return juce::Result::fail("Bridge reported error: " + getStringProperty(parsed, "error"));

    outState.sharedText = getStringProperty(parsed, "sharedText");
    outState.localA = getStringProperty(parsed, "localA");
    outState.localB = getStringProperty(parsed, "localB");
    outState.chatInboxA = getStringProperty(parsed, "chatInboxA");
    outState.chatInboxB = getStringProperty(parsed, "chatInboxB");
    outState.revision = getStringProperty(parsed, "revision");
    outState.conflict = getBoolProperty(parsed, "conflict", false);
    outState.conflictMessage = getStringProperty(parsed, "error");
    outState.cursorA = parseCursorObject(getObjectProperty(parsed, "cursorA"));
    outState.cursorB = parseCursorObject(getObjectProperty(parsed, "cursorB"));
    outState.transport = parseTransportObject(getObjectProperty(parsed, "transport"));

    return juce::Result::ok();
}
