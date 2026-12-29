[Airkeep](../../README.md) / [Automations](discovery.md) / [Русский](inputs.ru.md)

# Reuse one workflow for different reports

In 1.15.0-preview.1 you can design a website or Windows app workflow once and choose the dates, source and row limit on each manual run. Try the [sample report](../demo.html#en/parameters) in this build's demo. In the offline file, choose **Jump to… → Run inputs**. The example uses simulated data and never connects to a site.

## Set it up

1. Open **Automations → Website or app**. In a new connection, select an editable control and allow changes. Choose **Ask each run** for that action. Leave **Fixed** selected for constant text.
2. Choose a useful label and a short public key. Use up to 24 ASCII letters, digits and underscores, starting with a letter. Keep customer names, addresses and secrets out of the key.
3. Add the fields in the table, a refresh button and an integer total to read. You can wait for a change if the total should change. Two equal totals can cause a timeout.
4. Check the targets, save the connection and inspect the draft on the board. In the block properties you can require a field or narrow its integer range. To change the approved controls or allowed choices, set up a new connection and select it in the block.
5. Apply the board changes, enable the manual workflow and run it. Review the input form and action list before confirming. The next run starts with an empty form.

| Field | Key | Configuration |
|---|---|---|
| From | `start_date` | Required date |
| Through | `end_date` | Date, **Not before → start_date**. Presets cover today, the last 7 or 30 days, month to date and last month |
| Source | `source` | Choice of 2–24 labels. On a website, pick the permitted options directly from a standard drop-down |
| Row limit | `limit` | Integer from 1 to 500. Leaving an optional field blank preserves the current value in the target |
| Filter | `filter` | One line up to 256 UTF-8 bytes |

Dates use `YYYY-MM-DD`. Check that the app accepts this format. Integer bounds can range from −1,000,000,000 to 1,000,000,000. A custom website widget may require a separate action.

## What an agent can see

One form collects up to 16 inputs across nested groups. Reusing an approved action asks once. Use different keys for different controls. Workflows with inputs require manual launch. Cancelling the form leaves the previous result unchanged. External actions that have already run may be irreversible.

An agent with personal access can see the shared descriptors, types and bounds. For choices, it gets the count. Labels are kept in the local protected connection. The agent can prepare a draft and suggest stricter bounds. MCP cannot submit answers or launch this workflow.

Airkeep supplies an answer only to the approved control on this run. Answers stay out of the draft, Airkeep history and Airkeep backups. The website or app may retain submitted information. Never use passwords, payment information or security codes. Use manual sign-in. The form closes after five idle minutes. Locking the session cancels pending input and confirmation.
