[WSL Pulse](../../README.md) / [Automation](automation.md) / [Русский](connections.ru.md)

# Connections and recording

The 1.12.5 preview adds optional actions to the workflow editor. Start with a manual workflow and test it before enabling automatic triggers.

## Connect a destination

1. Open **Settings → Connections** or use the connection button in the selected step. Returning to the board keeps your draft.
2. Choose a type and give it a unique local name. Review the destination, permitted actions and data. Access for local MCP clients starts off.
3. Save and confirm locally. A workflow refers to the approved entry by an opaque ID. To change the destination, create a new entry and reassign the steps.
4. Choose the connection on a step. Use **Test route** for a simulation. **Send test** in Settings makes a real request after confirmation. It is available for messages and HTTP GET or HEAD.
5. Disable a connection to prevent new operations and interrupt an outstanding request to it. A remote server may already have processed the request. Removing an entry leaves its steps unresolved until reassigned.

Windows protects saved connection records with DPAPI for the current Windows user. The destination, credentials, saved field text and selectors stay outside the board. Workflow names, notification templates and literal HTTP bodies are ordinary workflow content. Keep secrets out of them. Use the private fields on the connection. Do not rely on this protection against other programs running as your account.

## Messages and HTTP

- **Notification** and **Log entry** stay local. For **Notification channel**, select one to four Telegram or webhook destinations and choose a severity. Each receives the same text. Pulse suppresses identical acknowledged messages to the same destination for 30 seconds. A failed delivery to one destination can coexist with a successful delivery to another.
- A Telegram entry takes the bot token and chat ID. A webhook receives JSON like `{"text":"Ready","severity":"info"}`. Use a separate **HTTP** connection for a different JSON format. A service may require its own relay. Dedicated Slack, Discord, Teams, ntfy and email adapters are outside this preview.
- Approve only the required method and address. HTTP supports GET, HEAD, POST, PUT, PATCH and DELETE over HTTPS, with HTTP allowed for local loopback testing. Options include bearer authentication, an API key and a custom X- header. Redirects fail. Only GET and HEAD allow up to two optional retries. Pulse never automatically repeats a write.
- In **Allowed variable names**, enter comma-separated names such as `load, ready`. Leaving it empty permits literal content only. Insert an integer or boolean from a previous step with `{load}`. Every destination must allow each variable. A sample JSON body is `{"cpu":{load},"online":{ready}}`.
- By default a 2xx reply succeeds. You can require a specific status. The result is a status code or an integer selected with a JSON Pointer like `/stats/count`. Booleans map to 0 or 1. HEAD has no body. Responses above 256 KiB are rejected. Use the failure port to handle an unavailable endpoint or an invalid result.

### Other services via HTTP POST

These are protocol examples based on provider documentation. Try them with a test recipient first. Enter URLs and keys only in the connection. HTTP steps do not apply notification deduplication.

| Provider | Setup and example body |
| --- | --- |
| [Slack](https://docs.slack.dev/messaging/sending-messages-using-incoming-webhooks/) | Use the channel's incoming webhook URL. Keep that URL private. `{"text":"Ready"}` |
| [Discord](https://docs.discord.com/developers/resources/webhook) | The example disables automatic mention parsing. Use `?wait=true` on a fresh webhook URL to wait for confirmation. `{"content":"Ready","allowed_mentions":{"parse":[]}}` |
| [ntfy](https://docs.ntfy.sh/publish/) | Send to the server root. Use access controls or a relay if the topic is private. This body reveals the topic to workflow readers. `{"topic":"demo","message":"Ready"}` |
| [Teams Workflows](https://learn.microsoft.com/en-us/connectors/teams/#when-a-teams-webhook-request-is-received) | Use the payload and authentication required by your workflow. For an Adaptive Card, check the message envelope and attachments. Use a relay if the flow needs rotating credentials. |
| [Microsoft Graph](https://learn.microsoft.com/en-us/graph/api/user-sendmail?view=graph-rest-1.0) | For email, use a trusted relay that handles Mail.Send permissions, recipients and OAuth renewal. Pulse has no built-in SMTP or OAuth client. |

## Browser steps

Create a **Browser** connection with the page URL and a list of allowed actions. In the graph select actions in the order you want, up to 20 per step. Keep sign-in and follow-up work in the same step. Each step opens a fresh InPrivate WebView2 session. Pulse retires the temporary profile afterwards. WebView2 may finish deleting locked files on a later start.

For a first read, wait for a unique CSS selector, then read an integer from visible text or count rows in a table. Only the last numeric result becomes the step output. Most actions require one visible match. Navigation and resources are restricted to the starting origin. Some sites depend on other domains and cannot run here.

For a table, **Count visible table rows** takes one table selector such as `#report`. **Column sum**, **Column minimum** and **Column maximum** take a cell selector such as `#report tbody td:nth-child(2)`. Choose visible, unmerged data cells from a single column of one table. Pulse rejects mixed columns, form fields, non-integer values, more than 5,000 matches and results outside ±1,000,000,000. Only the aggregate leaves the page.

Clicks, ordinary text entry, file selection and sign-in require interactive permission. Sign-in, MFA, CAPTCHA and file choice remain manual inside the Pulse window. Never configure a password or a one-time code as text. A screenshot requires separate local confirmation and saves a PNG in Pictures. Pages containing input controls or frames cannot be captured. Check the visible page before confirming. Remote agents cannot request file selection, manual sign-in or a screenshot through an action ID.

## Windows apps and recording

Choose a running app and add an allowed action. For a control, choose **Pick in 4 seconds**, bring the app forward and point at the control until it is highlighted. Pulse uses the control type and AutomationId. The app must expose supported UI Automation controls. Pulse skips controls that lack a reliable identifier. It never falls back to screenshots or OCR. [Windows.Media.Ocr](https://learn.microsoft.com/en-us/uwp/api/windows.media.ocr?view=winrt-26100) requires package identity on desktop, which the installer and portable build do not provide.

A step can wait for a control, read an integer from a label or, with permission, press a button, fill a normal edit box or change the window state. Keep a single matching window open in the foreground. An unexpected focus change, missing control, elevated target or locked session can stop execution. The administrator service never performs interactive steps.

To record, authorize button actions first. Choose **Record** in Connections or open **Record button presses** in the board library. Confirm the application, then use the visible controls to pause, finish or discard. Only approved button invocations and the time between them are captured. Pulse does not record keyboard input, pointer movement, screenshots or field contents. The limit is 20 events or 10 minutes. A lock, timeout or cancellation discards the recording.

Choose **Add to board** to create a disabled manual draft. Open the nested graph to edit delays, actions and data steps. Test the route, save, then enable it deliberately. [MCP access and action requests](access.md) have separate permissions. A client sees only approved IDs and action kinds.
