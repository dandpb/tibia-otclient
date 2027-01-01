---
name: check-otclient
description: Validate the OTClient changes offline and report the first failure and any missing coverage.
agent: agent
---

Use the [OTClient QA skill](../../.agents/skills/otclient-qa/SKILL.md).
Inspect the requested paths or the changes in this checkout. If the checkout
is clean, run the CI decisions and Lua checks. Keep the repository, index and
local client installation unchanged. Report which behaviors are still untested.
