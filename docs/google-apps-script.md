# Google Apps Script bridge

Paste this into Apps Script, deploy as a web app (`Anyone`).

```javascript
const DOC_ID = 'REPLACE_WITH_YOUR_DOC_ID';

function doPost(e) {
  try {
    const payload = JSON.parse(e.postData.contents || '{}');
    if (payload.action !== 'sync') {
      return json({ ok: false, error: 'Unsupported action' });
    }

    const playerId = String(payload.playerId || 'A').toUpperCase() === 'B' ? 'B' : 'A';
    const sharedText = String(payload.sharedText || '');
    const localText = String(payload.localText || '');
    const sharedDirty = !!payload.sharedDirty;
    const localDirty = !!payload.localDirty;
    const chatDirty = !!payload.chatDirty;
    const chatMessage = String(payload.chatMessage || '');
    const transportDirty = !!payload.transportDirty;
    const knownRevision = String(payload.knownRevision || '0');
    const cursor = normalizeCursor(payload.cursor);
    const transport = normalizeTransport(payload.transport);

    const doc = DocumentApp.openById(DOC_ID);
    const body = doc.getBody();

    const existing = body.getText();
    const parsed = safeParse(existing);
    const currentRevision = String(parsed.revision || '0');
    const hasWriteIntent = sharedDirty || localDirty || chatDirty || transportDirty;
    let changed = false;

    if (playerId === 'A' && !sameCursor(parsed.cursorA, cursor)) {
      parsed.cursorA = cursor;
      changed = true;
    }
    if (playerId === 'B' && !sameCursor(parsed.cursorB, cursor)) {
      parsed.cursorB = cursor;
      changed = true;
    }

    if (hasWriteIntent && knownRevision !== currentRevision) {
      if (changed) {
        body.clear();
        body.appendParagraph(JSON.stringify(parsed));
      }

      return json({
        ok: true,
        conflict: true,
        error: 'Revision conflict',
        sharedText: parsed.sharedText,
        localA: parsed.localA,
        localB: parsed.localB,
        chatInboxA: parsed.chatInboxA,
        chatInboxB: parsed.chatInboxB,
        revision: currentRevision,
        updatedAt: parsed.updatedAt,
        cursorA: parsed.cursorA,
        cursorB: parsed.cursorB,
        transport: parsed.transport,
      });
    }

    if (sharedDirty && parsed.sharedText !== sharedText) {
      parsed.sharedText = sharedText;
      changed = true;
    }
    if (localDirty && playerId === 'A' && parsed.localA !== localText) {
      parsed.localA = localText;
      changed = true;
    }
    if (localDirty && playerId === 'B' && parsed.localB !== localText) {
      parsed.localB = localText;
      changed = true;
    }
    if (chatDirty && chatMessage.trim().length > 0) {
      const stamp = Utilities.formatDate(new Date(), 'UTC', 'HH:mm:ss');
      const line = '[' + stamp + '] ' + playerId + ': ' + chatMessage.trim();
      if (playerId === 'A') {
        parsed.chatInboxB = appendLine(parsed.chatInboxB, line);
      } else {
        parsed.chatInboxA = appendLine(parsed.chatInboxA, line);
      }
      changed = true;
    }
    if (transportDirty && !sameTransport(parsed.transport, transport)) {
      parsed.transport = transport;
      changed = true;
    }

    if (changed) {
      parsed.revision = String(Number(parsed.revision || '0') + 1);
      parsed.updatedAt = new Date().toISOString();
      body.clear();
      body.appendParagraph(JSON.stringify(parsed));
    }

    return json({
      ok: true,
      conflict: false,
      sharedText: parsed.sharedText,
      localA: parsed.localA,
      localB: parsed.localB,
      chatInboxA: parsed.chatInboxA,
      chatInboxB: parsed.chatInboxB,
      revision: parsed.revision,
      updatedAt: parsed.updatedAt,
      cursorA: parsed.cursorA,
      cursorB: parsed.cursorB,
      transport: parsed.transport,
    });
  } catch (err) {
    return json({ ok: false, error: String(err) });
  }
}

function safeParse(text) {
  try {
    const o = JSON.parse(text || '{}');
    return {
      sharedText: String(o.sharedText || ''),
      localA: String(o.localA || ''),
      localB: String(o.localB || ''),
      chatInboxA: String(o.chatInboxA || ''),
      chatInboxB: String(o.chatInboxB || ''),
      revision: String(o.revision || '0'),
      updatedAt: String(o.updatedAt || ''),
      cursorA: normalizeCursor(o.cursorA),
      cursorB: normalizeCursor(o.cursorB),
      transport: normalizeTransport(o.transport),
    };
  } catch (err) {
    return {
      sharedText: '',
      localA: '',
      localB: '',
      chatInboxA: '',
      chatInboxB: '',
      revision: '0',
      updatedAt: '',
      cursorA: normalizeCursor({}),
      cursorB: normalizeCursor({}),
      transport: normalizeTransport({}),
    };
  }
}

function normalizeCursor(c) {
  const source = c || {};
  return {
    sharedCaret: numberOrZero(source.sharedCaret),
    sharedSelStart: numberOrZero(source.sharedSelStart),
    sharedSelEnd: numberOrZero(source.sharedSelEnd),
    localCaret: numberOrZero(source.localCaret),
    localSelStart: numberOrZero(source.localSelStart),
    localSelEnd: numberOrZero(source.localSelEnd),
  };
}

function sameCursor(a, b) {
  return a.sharedCaret === b.sharedCaret &&
    a.sharedSelStart === b.sharedSelStart &&
    a.sharedSelEnd === b.sharedSelEnd &&
    a.localCaret === b.localCaret &&
    a.localSelStart === b.localSelStart &&
    a.localSelEnd === b.localSelEnd;
}

function normalizeTransport(t) {
  const source = t || {};
  const bpm = Number(source.bpm);
  const beatAnchor = Number(source.beatAnchor);
  const startTimeMsUtc = Number(source.startTimeMsUtc);
  return {
    bpm: Number.isFinite(bpm) ? Math.max(20, Math.min(300, bpm)) : 120,
    playing: !!source.playing,
    countIn: !!source.countIn,
    beatAnchor: Number.isFinite(beatAnchor) ? Math.max(0, beatAnchor) : 0,
    startTimeMsUtc: Number.isFinite(startTimeMsUtc) ? Math.max(0, Math.floor(startTimeMsUtc)) : Date.now(),
  };
}

function sameTransport(a, b) {
  return Number(a.bpm) === Number(b.bpm) &&
    !!a.playing === !!b.playing &&
    !!a.countIn === !!b.countIn &&
    Number(a.beatAnchor) === Number(b.beatAnchor) &&
    Number(a.startTimeMsUtc) === Number(b.startTimeMsUtc);
}

function numberOrZero(v) {
  const n = Number(v);
  return Number.isFinite(n) ? Math.max(0, Math.floor(n)) : 0;
}

function appendLine(existing, line) {
  const current = String(existing || '').trim();
  if (!current) return line;
  return current + '\\n' + line;
}

function json(obj) {
  return ContentService
    .createTextOutput(JSON.stringify(obj))
    .setMimeType(ContentService.MimeType.JSON);
}
```

## Notes

- The app sends dirty flags so idle clients poll without overwriting active edits.
- The bridge rejects stale writes using `knownRevision` and returns `conflict: true`.
- Cursor and selection for each player are synced in `cursorA` / `cursorB`.
- Directed chat is synced in `chatInboxA` / `chatInboxB` (messages are delivered to the other player).
- Transport is shared in `transport` (`bpm`, `playing`, `countIn`, `beatAnchor`, `startTimeMsUtc`).
- If your deployment requires auth, anonymous app instances will fail; set it to allow public access.
