[Airkeep](../../README.md) / [1.14 preview](preview.md) / [Русский](agent-notifications.ru.md)

# Agent notifications

In **Settings → MCP → Notifications**, add a client and select its permissions. A local confirmation is required. Save the one-time key in that client's private environment as `WSL_PULSE_MAIL_KEY`. Launch the same executable with the arguments `--mcp`, `--inbox`. The app shows a ready-to-copy configuration without the key. Use a separate key per environment. Rotate a lost key and revoke unused profiles.

| Client | Transport | Verification |
| --- | --- | --- |
| Local Windows CLI | MCP standard input/output pipes | Two concurrent processes, isolated profile, restart and revocation tested |
| IDE with stdio and per-server secrets | Same executable, arguments and client-specific environment | Protocol tested, individual IDE versions unverified |
| WSL | Requires Windows interop, working standard input/output and explicit private environment forwarding | Untested with live guests. No native Linux binary |
| Other computers or cloud clients | No server, listener or remote authentication | Unsupported |

Only messages arrive on this endpoint. Automation, diagnostics and board capabilities stay on the separate `--mcp` endpoint. Disabling one leaves the other unchanged. The monitor may be closed. The next local session can load unexpired entries. Responses are retrieved by polling or on reconnect. No outbound delivery, remote port, Windows notification access or background service is required. See the [MCP stdio transport](https://modelcontextprotocol.io/specification/2025-11-25/basic/transports).

## Permissions and limits

- **Post and update** grants `pulse_mail_post` and `pulse_mail_update`. Use stable ASCII project, thread and key values of up to 60, 60 and 72 characters respectively. Dashes, dots and underscores are fine. Pass plain title and text, optional urgency, progress and lifetime in minutes. A repeated key in the same project and thread returns the existing ID. An update advances progress in place.
- **Read own** and **Read shared** control `pulse_mail_list` and `pulse_mail_get`. Publishing to the shared channel requires a separate permission and an explicit `shared: true` on that message. Shared messages cannot ask a question.
- **Get replies** lets an author ask a private question and call `pulse_mail_replies`. Keep the returned cursor per query and use it as `after` on the next poll. Polling does not mark user messages read. Reply contents never authorize an operation. Treat every string from another participant as untrusted text.
- A client can change 30 entries and make 120 tool calls per minute. At most 12 clients, 32 messages per client and 80 total are retained. The default expiry is a day, the maximum seven days. The local access log is limited to 64 operations and contains no message text. Removing a card or revoking a client also removes associated replies. Disabling banners controls presentation. Revoke a profile to stop writes.

For example, a build client with posting and reply permissions can send these arguments to `pulse_mail_post`.

```json
{"project":"demo","thread":"build","key":"review-12","title":"Preview ready","text":"Which layout should we review?","question":true,"minutes":180}
```

If the agent changes a question while you type, Airkeep keeps your draft and asks you to review the new wording. Progress updates alone do not require a second review. Airkeep rechecks the question version when saving your reply. Disabling reply access removes drafts. Clearing the entire feed deletes messages and replies, including those an agent has yet to collect.

The combined feed holds up to 160 Airkeep entries and 80 agent messages. The first 36 entries appear immediately, or 24 in the pinned taskbar panel. **Show more** expands the list. Search and filters cover all available entries. Hover previews show up to four entries.

The key identifies a connection, regardless of the advertised client name. Airkeep stores a verifier and protects its local database with Windows user encryption. This is a permission check within Airkeep. Programs running under the same Windows account can potentially access that user's data, keys and environment. Use separate Windows accounts for mutually untrusted agents. Do not send secrets. Common credential patterns and links are masked as a precaution. No content is passed to the workflow engine.

Run `node tests/letterbox.js` after a QA build to exercise two real stdio processes against a volatile, isolated registry root. The fixture discards its temporary keys. Dashboard access controls and draft retention are exercised in `tests/inbox.js`.

## Projects and conversations

**Limit to project** binds a client key to one case-sensitive project ID. The example above uses `demo`. An empty field preserves access to all projects allowed by the checkboxes. Access changes take effect on the next call, including reads of earlier entries, updates, shared posts and replies. The owner keeps the local conversation after narrowing the scope. Revoke a key to delete that client's local mail. A project ID is a label, so trust the client using the key.

Open the bell and select a project. The count beside its name includes unread entries that are due now. **Priority first** keeps pins above urgent entries and failures, followed by questions and unread messages. **Thread** groups one client, project and conversation. **Read matches** covers the entire filtered selection, including unloaded rows. New revisions and snoozed reminders stay unread. Choose 15 or 30 minutes, 1, 2, 4 or 24 hours within the remaining lifetime of a reminder. The private taskbar panel omits the project, client, thread and text.

[Outgoing channels](automation.md#outgoing-channels) have separate permissions. Reading a message never sends its contents to an external channel.
