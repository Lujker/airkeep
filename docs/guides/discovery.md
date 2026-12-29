[Airkeep](../../README.md) / [Permissions](access.md) / [Русский](discovery.ru.md)

# From a visible control to a workflow

In Airkeep 1.14.0 you can select the exact controls to share or give one agent temporary permission to look for them across a site or window. Both paths lead to a plan that you review in Airkeep.

## Try it without a client

1. Open **Automations → Website or app** and try the example. In the [offline demo](https://github.com/Lujker/wsl-pulse/releases/latest/download/Airkeep-Demo.zip) open **Airkeep-Try.html** with `#en/actions/inspect` for the site or `#en/actions/inspectapp` for the window. These links open the control picker directly. In the standalone Airkeep-Practice.html, **Lesson** at the top shows six examples for saved actions.
2. Choose **MCP**. Select controls and check the editable names. In the example you can select all.
3. Choose **Try sharing → Show sample response**. Check actions and delays. Choose **Add to editor** or append them to existing steps. This sample uses a local response and has no external connection.
4. Seek to a step on the timeline, resume playback and adjust the delay before an action. Rehearsal shows the order. The real target can still behave differently.
5. In a real workflow expand the action card on the board. Select a row to edit that step. Apply board changes after checking them.

For the new navigation example, choose **MCP → Whole site** or **Selected window**, then **Try sharing**. Visit the sample Reports section and request a sample response. Previous visits are included automatically. The example uses fixture data only.

See [Run inputs](inputs.md) in the 1.15 preview to choose a report period and source without editing the workflow.

## Connect a trusted client

1. In **Settings → MCP** choose **Personal keys only**. If you already use **Summary and drafts**, check the [access differences](access.md). Sharing your PC summary is optional.
2. Choose **+ Agent** and give it a recognizable name. Enable **Explore a page or window**. To receive a plan, also enable **Propose drafts**. No saved action grant is needed for exploration.
3. Confirm issuance. The secret appears once. In your trusted client launch local `WslPulse.exe` with `--mcp --actions`. Use the client's secret store to supply the `AIRKEEP_ACTION_KEY` environment variable only to that process. Keep the key out of prompts, arguments, screenshots and source control. Rotate a lost key and reconnect.
4. Check the tools list. Exploration uses `airkeep_inspect_interface`. Returning a plan also requires `airkeep_propose_actions`. Inbox clients have separate credentials.

## Add the Airkeep skill

Open **Settings → MCP → Guide**. Copy the folder path and import the entire `airkeep-mcp` folder using your client's skill mechanism. For a client on another machine, transfer only this skill folder or the separate skill ZIP. Keep the executable, connection and key in the Windows session running Airkeep. The skill is plain text. It cannot establish a connection or grant permission.

If your client does not use skills, choose an example in Guide and copy the prompt. After opening a share, **Copy request** includes instructions for the chosen agent. Clients using the MCP initialization handshake also receive hints for their current rights. See the [skill](../../skills/airkeep-mcp/SKILL.md) and [tested requests](../../skills/airkeep-mcp/references/examples.md).

## Let an agent find the route

1. Enable **Explore sections** for this one client. Use **Propose drafts** if you want a plan. Older keys do not gain navigation automatically.
2. In **Automations → Website or app** select the starting page or one app window. For a proposed filter or button press, allow input in the editor before opening the target. During discovery the agent still cannot type or press command buttons.
3. Choose **Actions → MCP → Whole site** or **Selected window**. Choose the agent and a duration of 1, 3 or 5 minutes. Check the target and permission prompt. Open only trusted targets. The short captions on each screen may include private information. Use the controls-only option if you need to rename or exclude them first.
4. Tell the agent what you want. For example, “Find Analytics and then Orders. Propose choosing a period, refreshing once and waiting up to 12 seconds for the total to change. Leave the period to me.”
5. Check the visible trail. To stop, end the share from this panel. To keep the plan, import it before the timer expires. Supply the period locally, check the actions and save the manual workflow disabled. Rehearsal does not repeat the live navigation.

The agent inspects the current list and may use `query` to filter by name or role. Only entries offering `visit` may be sent to `airkeep_visit_section` with the current session, screen and element IDs. A queued move is still pending. Inspect again after a second, verify the new screen and discard old IDs. One plan contains up to 20 steps including up to 8 earlier visits. Propose only actions on the final screen.

Supported website routes are ordinary navigation links within the original scheme, host and port. Links with parameters, downloads, redirects and arbitrary addresses are excluded. Supported Windows tabs must be uniquely identified in the same window and show a change of content. No coordinate fallback is used. At most 40 supported items appear per screen. Some controls below the fold are included without scrolling. A page load or tab change can affect the real application.

## Share only selected controls

In the editor choose a new site in the temporary browser in selection mode, or an eligible open Windows window. Under **Actions** choose **MCP**. Existing saved actions use a separate catalog. Navigate to the desired page yourself before sharing. Interactions in live mode are real.

Choose the agent and a duration of 1, 3 or 5 minutes. Review up to 40 visible controls. Select only what you need and replace identifying labels with neutral names. Give each selected control a different name. Choose **Review access** and confirm locally. Choose **Copy request**. The template includes instructions for the allowed tools and omits the key, address and control names. Paste it into the agent chat and add your goal. Here is a sample request.

> Inspect available controls. Propose filling Filter, clicking Search after two seconds, then reading the Total count. I will supply the filter value. Tell me if a required control is missing.

The agent calls `airkeep_inspect_interface` with `{}`, checks `canPropose` and submits one plan with 1–20 steps. Here is an illustrative `airkeep_propose_actions` request. Substitute IDs from the current response and use only each control's listed actions.

```json
{
  "session": "<session>",
  "steps": [
    { "element": "<filter>", "action": "fill" },
    { "element": "<search>", "action": "click", "delay": 2 },
    { "element": "<total>", "action": "read" }
  ]
}
```

The optional delay before an action is an integer from 0 to 60 seconds. Supply text and choice values locally. A proposed read does not send its result to the agent. Dismiss the response or transfer it into the editor. Verify controls, fill in values, check the steps and save deliberately. A new manual workflow starts disabled. This client cannot run it.

## Limits and revocation

- End a session in the editor at any time. Confirm a fresh one for a different page, window or second response. Expired IDs are rejected. Material already read can remain with the client or its model provider.
- The agent receives no screenshots, field values, page trees, addresses or selectors through these tools. A label can disclose information. Use a trusted client. Only the explicit timed navigation grant allows supported moves in the selected target.
- For [saved action proposals](access.md), first share actions on the connection, then grant a subset to each client. Change permissions, rotate the key or revoke it in **Settings → MCP**. Issuing the first key closes general access to website and app actions even after all keys have been revoked.
- Keys distinguish trusted clients inside Airkeep. Avoid untrusted software running under your Windows account. Turn MCP off to close access to these tools. Also turn MCP off in this version before opening older binaries.
