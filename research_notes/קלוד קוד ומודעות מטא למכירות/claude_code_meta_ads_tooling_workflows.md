# Claude Code / Claude + Meta Ads: Tooling Ecosystem and Practitioner Workflows (state as of Dec 2026)

Method and reliability notes (read first):
- Research date: 2026-12-13. This session's network blocked direct fetches of most non-GitHub sites (developers.facebook.com, business.meta.com, contextbolt.com, paidsync.ai, admove.ai, adsuploader.com). Reddit is blocked for both search and fetch. Claims from those sites come from search-engine result summaries and are marked **(snippet)**. GitHub READMEs were fetched in full and are marked **(fetched)**.
- "N src" = the number of independent authors or organizations that support a claim. Vendor-authored sources count, but they are labelled **VENDOR**. Most of the web material on this topic is written by vendors (MCP/SaaS sellers, agencies doing SEO), so truly independent corroboration is thinner than raw source counts suggest.
- Anything dated before 2026-06 is labelled **[pre-Jun-2026]**.
- I found no direct Reddit threads. Reddit sentiment appears below only as second-hand quotes inside vendor blogs.

## 1. Connection options: how Claude Code / Claude is wired to Meta Ads, plus tokens, permissions and rate limits

### Takeaway
By late 2026 there are four common routes. (1) Meta's own first-party **Ads MCP server** (`mcp.facebook.com/ads`) and **Ads CLI**, launched in open beta on 2026-04-29 and opened to any developer app on 2026-07-16. (2) Third-party MCP servers, with Pipeboard the most cited, plus several open-source GitHub servers. (3) Direct Graph/Marketing API scripts that Claude Code writes, using system-user or long-lived user tokens, which people use mostly when the official MCP isn't enabled for an account. (4) Read-only routes: CSV exports fed to Claude Code skills, or reporting connectors such as Supermetrics, Windsor.ai, Porter and Funnel. Claude Code skills, plugins and subagents sit on top of any of these routes.

### Cited Findings

**A. Meta's official Ads AI Connectors (MCP server + CLI)**
- Meta launched "Ads AI Connectors" in **open beta on 2026-04-29 [pre-Jun-2026]**: a Meta-hosted MCP server at `mcp.facebook.com/ads` plus an Ads CLI. **4+ src**: [Meta dev blog – Introducing Ads CLI (2026-04-29)](https://developers.facebook.com/blog/post/2026/04/29/introducing-ads-cli/) (snippet); [Meta Business news – Introducing Meta Ads AI Connectors](https://business.meta.com/news/meta-ads-ai-connectors/) (snippet); [paidsync.ai](https://paidsync.ai/blog/official-meta-ads-mcp-guide) (snippet, VENDOR); [admove.ai](https://www.admove.ai/blog/metas-mcp-and-cli-for-advertisers) (snippet, VENDOR).
- Meta's announcement pitches the connectors as linking an ad account to an AI agent "with no developer credentials or coding needed." Digiday reports they went to eligible advertisers globally, and that at launch they worked with MCP assistants "such as ChatGPT and Claude." Access depends on the advertiser's plan inside each AI tool. **2 src** (Meta plus independent trade press): [Meta Business news](https://business.meta.com/news/meta-ads-ai-connectors/) (snippet); [Digiday – Meta opens its ad ecosystem to third-party AI tools](https://digiday.com/marketing/meta-opens-its-ad-ecosystem-to-third-party-ai-tools/) (snippet).
- **2026-07-16:** Meta's developer blog announced that the ads MCP server "is now available for developers," meaning any developer with their own Meta app. The post covers creating and managing A/B tests and conversion lift studies, and says agent-control rules can be managed in bulk through the Marketing API. **1 primary src + 2 secondary**: [Meta dev blog 2026-07-16](https://developers.secure.facebook.com/blog/post/2026/07/16/meta-ads-mcp-server/) (snippet); [PPC Land – Meta opens ads MCP to any app](https://ppc.land/meta-opens-ads-mcp-to-any-app-cutting-integration-code-to-zero/) (snippet); [hypd.ai](https://www.hypd.ai/resources/blog/best-meta-ads-mcp-servers) (snippet, VENDOR).
- Meta's dev docs describe the server as remote-hosted and usable by any MCP-compatible agent. Its tools cover reporting, ad and campaign creation, catalogs, signals, A/B tests and lift studies, and activity logs. **1 primary src**: [Meta dev docs – Ads MCP Server overview](https://developers.facebook.com/documentation/ads-commerce/ads-ai-connectors/ads-mcp-server/ads-mcp-server-overview) (snippet).
- **Advertising Week (Oct 2026):** Meta expanded the MCP server's use cases to include uploading creative, previewing ads, and "tracking performance with trends and drill-downs." The report names ten integration partners, among them Snowflake, Triple Whale and Kochava. **2 src**: [Marketing Dive – Meta introduces new AI-powered tools at Advertising Week](https://www.marketingdive.com/news/meta-introduces-new-ai-powered-tools-at-advertising-week/832517/) (snippet); [relevantaudience.com](https://www.relevantaudience.com/meta/meta-advertising-week-new-york-2026-ad-tools/) (snippet).
- **Partnership Ads via MCP** were announced around IAB Global Creator Week. One source says Meta's MCP overview does not yet list them and that availability varies by market, so treat them as announced, not confirmed live. **2 src**: [Meta Business news – IAB Global Creator Week](https://business.meta.com/news/iab-global-creator-week-making-it-easier-for-businesses-to-partner-with-creators/) (snippet); [ethankramer.com](https://www.ethankramer.com/blog/meta-ads-mcp-partnership-ads) (snippet).
- **Tool count conflicts.** Launch-era guides say **29 tools** ([pasqualepillitteri.it, Apr 2026](https://pasqualepillitteri.it/en/news/1707/official-meta-ads-mcp-claude-29-tools-2026), [soku.ai](https://soku.ai/blog/meta-ads-mcp-guide), [claudefa.st](https://claudefa.st/blog/tools/mcp-extensions/meta-mcp-cli); all snippet). contextbolt cites Meta's docs as listing **91** ([contextbolt](https://contextbolt.com/blog/meta-ads-mcp/), snippet). Other guides say **95** (cited in [thepromptwarrior search result set](https://www.thepromptwarrior.com/p/my-claude-code-now-manages-my-meta-ads), snippet). Likely explanation: the count grew between April and October 2026 (see Inferences).
- **Setup in Claude (chat/Desktop):** add a custom connector, paste the server URL, then sign in with Facebook and pick which businesses and ad accounts to share. Access is read-only or read+write and can be revoked under Business Suite → Business Integrations. **5+ src, all VENDOR or practitioner guides**: [Vaizle](https://insights.vaizle.com/how-to-connect-facebook-ads-to-claude-using-meta-ads-mcp/), [Porter Metrics](https://portermetrics.com/en/tutorial/claude/chat-meta-ads/), [Mika Reyes](https://mikareyes.com/ai/how-to-connect-meta-ads-to-claude), [skaler.app](https://skaler.app/blog/how-to-connect-meta-ads-mcp-claude), [learnaiwithmariah](https://learnaiwithmariah.com/guides/meta-ads-mcp/) (all snippet).
- **Claude Code route:** one guide's `claude mcp add` command includes a **Meta app ID**, and the steps say to create or reuse an app at developers.facebook.com and add the use case **"Create & manage ads with ads MCP server."** Sources conflict on whether a developer app is needed. adsuploader says there is "no developer app to register," and claudefa.st's headline is "Skip the Developer App." **Conflict, 3 src**: [enrichlabs / vaizle search set](https://www.enrichlabs.ai/blog/meta-ads-mcp) (snippet); [adsuploader](https://adsuploader.com/blog/meta-ads-mcp-vs-cli) (snippet); [claudefa.st](https://claudefa.st/blog/tools/mcp-extensions/meta-mcp-cli) (snippet).
- **Permission:** Meta's permissions reference lists a dedicated **`ads_mcp_management`** permission for the MCP server, separate from the Marketing API permissions used for rules. **1 primary src**: [Meta Permissions Reference](https://developers.facebook.com/docs/permissions) (snippet).
- **Account-by-account rollout:** accounts not yet enabled return `is_ads_mcp_enabled: false` and "This ad account is not enabled for the Ads MCP." Changing roles, permissions or app settings does not flip the flag, and the connector has no fallback. **2 src**: [carljibrilsulaimanii/claude-meta-ads-api-access-without-mcp](https://github.com/carljibrilsulaimanii/claude-meta-ads-api-access-without-mcp) (fetched); [paidsync.ai](https://paidsync.ai/blog/official-meta-ads-mcp-guide) (snippet, VENDOR).
- Cost: free during open beta. **1 src**: [hypd.ai](https://www.hypd.ai/resources/blog/best-meta-ads-mcp-servers) (snippet, VENDOR).
- **Ads CLI:** Meta's dev blog presents it as a terminal tool for creating and analyzing campaigns, with new resources **defaulting to PAUSED**. Third-party guides **disagree on the install package**: some say npm `@meta/ads-cli` with `meta auth login`, others pip/uv `meta-ads` (Python 3.12+). Claude Code calls the CLI as a shell command and may need a project allowlist. **1 primary + 4 conflicting secondary**: [Meta dev blog](https://developers.facebook.com/blog/post/2026/04/29/introducing-ads-cli/) (snippet); [Meta Ads CLI docs](https://developers.facebook.com/documentation/ads-commerce/ads-ai-connectors/ads-cli/ads-cli-overview) (snippet); [GoMarble](https://www.gomarble.ai/ai-tools/meta-ads-cli/), [Doop](https://doop.design/blog/meta-ads-cli-claude-code-codex), [get-ryze](https://www.get-ryze.ai/blog/meta-ads-cli-with-claude-code) (snippet, VENDOR).
- **Claude's connector directory:** a search of claude.com found **no Meta-published connector**. Third-party directory connectors that touch Meta Ads include Adspirer (Anthropic-verified; `meta_ads_read`/`meta_ads_write`; Ad Library research; Pixel audits), Windsor.ai (Anthropic-verified; confirms each change; creates paused), Supermetrics, Funnel, Motion Creative Analytics (fatigue and declining creatives), AdWhispr (paused until confirmed), Helena (Enrich Labs) and Toffu. **1 src (directory listings)**: [claude.com marketplace – Adspirer](https://claude.com/marketplace/connectors/adspirer-social-ads), [Windsor.ai](https://claude.com/marketplace/connectors/windsor-ai), [Supermetrics](https://claude.com/marketplace/connectors/supermetrics), [Motion](https://claude.com/marketplace/connectors/motion), [AdWhispr](https://claude.com/marketplace/connectors/adwhispr-ads) (snippet).

**B. Third-party MCP servers**
- **Pipeboard `meta-ads-mcp`** (fetched README) is hosted at `https://meta-ads.mcp.pipeboard.co/` and auth goes through a Pipeboard login or a `token` URL parameter. A local install requires your own Meta dev app. The README documents **28 tools (19 read, 9 write**: create_campaign/adset/ad/creative, update_ad/adset/creative, upload_ad_image, create_budget_schedule). The "family" section claims 130+ hosted tools. Writes require explicit confirmation and new campaigns default to PAUSED. It states it "is not Meta's official server." License is **BUSL-1.1**, converting to Apache-2.0 on 2029-01-01. ~1.4k stars, 291 forks. Rate limits are mentioned only as a shared "rate-limit ceiling." [GitHub pipeboard-co/meta-ads-mcp](https://github.com/pipeboard-co/meta-ads-mcp) (fetched). The README positions Meta's MCP as the first-party single-platform option and Pipeboard as cross-platform (11 ad platforms).
- Pipeboard pricing (VENDOR, snippet): Free plan = **30 AI tool executions per week and 2 ad accounts**. Pro $29.90, Premium $99, Agency $199 per month. One competitor source says Pro is capped at 500 executions per week, which conflicts with the pricing page's "unlimited." [pipeboard.co/pricing](https://pipeboard.co/pricing); [adkit.so comparison](https://adkit.so/comparisons/pipeboard-vs-meta-ads-mcp) (snippet).
- Practitioners who **actually used Pipeboard with Claude Code**: Moritz Kremb, "My Claude Code now manages my Meta ads," **2026-05-23 [pre-Jun-2026]** ([thepromptwarrior](https://www.thepromptwarrior.com/p/my-claude-code-now-manages-my-meta-ads), snippet); the claude-media-buyer repo, whose author says Meta's own connector "isn't in the engine yet" ([GitHub PlasmaLemur88/claude-media-buyer](https://github.com/PlasmaLemur88/claude-media-buyer), fetched); and the YSY-99 field guide, which ships Pipeboard configs ([GitHub YSY-99/meta-ads-api-field-guide](https://github.com/YSY-99/meta-ads-api-field-guide), fetched). **3 independent src** that Pipeboard is a common practitioner choice.
- Other open-source and source-available servers, with GitHub search data as of 2026-12-13 ([gh search](https://github.com/search?q=meta+ads+mcp&type=repositories)):
  - `mikusnuz/meta-ads-mcp`: 135 tools, Marketing API v25.0, ~97 stars.
  - `gomarble-ai/facebook-ads-mcp-server`: ~371 stars.
  - `EfrainTorres/armavita-meta-ads-mcp`: v26, token redaction.
  - `brandu-mos/konquest-meta-ads-mcp`: "supervised"; 57 MIT tools plus 41 paid; all ads PAUSED; budget governors; naming gate; rollback journal; system-user token plus `appsecret_proof` recommended ([GitHub](https://github.com/brandu-mos/konquest-meta-ads-mcp), fetched, VENDOR open-core).
  - `get-mcp-ads/meta-ads-mcp-server`: 41 read tools plus 23 opt-in "preview-first" writes ([GitHub](https://github.com/get-mcp-ads/meta-ads-mcp-server), snippet).
  - **Caution:** two vendor-linked repos show very high star counts (`Ryze-AI-Adgent/marketing-engineering-skills` ~9.3k, `irinabuht12-oss/google-ads-meta-ads-mcp` ~9.0k). I could not verify these stars as organic.

**C. Direct Marketing/Graph API scripts (Claude Code writes the code)**
- When the official MCP isn't enabled for an account, one practitioner repo gives Claude **read-only** access through direct Graph API calls. Token options it describes:
  - **System user token:** never expires, but requires a business-owned app and portfolio admin rights. Non-admins get blocked.
  - **Long-lived user token:** ~60 days, re-extend around day 55, stored in `~/.meta-ads/token`. Dev-tier "Limited access" is enough and App Review isn't needed.

  [GitHub carljibrilsulaimanii](https://github.com/carljibrilsulaimanii/claude-meta-ads-api-access-without-mcp) (fetched).
- **Permissions:** `ads_read` covers reporting (spend, creative, targeting, insights). `ads_management` covers reading and managing ads. Pixel `/stats` diagnostics additionally need `ads_management` + `business_management`, otherwise they fail with `(#100) Permission Denied`. **2 src**: [Meta Marketing API rate-limiting docs](https://developers.facebook.com/documentation/ads-commerce/marketing-api/overview/rate-limiting) (snippet); [carljibrilsulaimanii repo](https://github.com/carljibrilsulaimanii/claude-meta-ads-api-access-without-mcp) (fetched).
- **Rate limits (Business Use Case, per ad account):**
  - `ads_management` quota: **300 + 40×active ads/hour on Dev/"Limited" tier** vs **100,000 + 40×active ads on "Full"**.
  - Insights quota: 600 vs 190,000 base, plus 400 per active ad.
  - Create/edit calls are capped at **100 rps per app per ad account**.
  - Edits to the same object: **one every 30 seconds** by default.
  - Monitor the `x-business-use-case-usage` header. Throttle errors are **80004** and **613/subcode 5044001**.
  - The tier names changed ("Standard"→"Limited", "Advanced"→"Full"), and the Full-access threshold dropped to **500 calls in 15 days**.

  **2 src** (Meta primary + practitioner repo restating 300+40×active_ads): [Meta Marketing API Rate Limiting](https://developers.facebook.com/documentation/ads-commerce/marketing-api/overview/rate-limiting) (snippet); [YSY-99 field guide](https://github.com/YSY-99/meta-ads-api-field-guide) (fetched).
- Practitioner-documented API gotchas, all from the YSY-99 field guide (fetched, "last verified for Marketing API v24.0, Oct 2025" [pre-Jun-2026]):
  - Budgets can be changed at most **4×/hour per ad set**. Changing 5+ budgets in an hour locks the ad set for 60 min (subcode **1487225**).
  - Python SDK auto-pagination can silently trip rate limits around 25 pages.
  - Reusing an image hash from another ad account renders a placeholder with no error.
  - Unique metrics (reach, frequency) over windows longer than 28 days fail often.
  - `CONVERSIONS`/`LINK_CLICKS` objectives are deprecated in favour of `OUTCOME_*`.
  - Legacy ASC/AAC campaigns are being retired (v25.0), with migration via `migrate_to_advantage_plus`.
- Data-freshness gotchas: Meta **restates roughly the last 28 days** of data, insights history is a rolling **37 months**, pin the API version, and Graph API **v26.0** was current when the repo was built. [carljibrilsulaimanii repo](https://github.com/carljibrilsulaimanii/claude-meta-ads-api-access-without-mcp) (fetched).

**D. No-API / data-connector routes**
- **CSV export → Claude Code skill** (no tokens at all):
  - media-buyer-kit: "No API keys… no MCP," and the data stays local ([GitHub](https://github.com/diegolimafernandes07-rgb/media-buyer-kit), fetched).
  - claude-ads / "Paid Ads" v3.0.0: takes Meta UI CSV exports, ~11.7k stars ([GitHub AgriciDaniel/claude-ads](https://github.com/AgriciDaniel/claude-ads), fetched).
  - Mike Futia's X post: "Export your CSV from Ads Manager → drop it into Claude → … account health score" ([X](https://x.com/mikefutia/status/2044085027861082544), snippet, date unverified).

  **3 independent src.**
- **Supermetrics** and **Windsor.ai** both offer Meta Ads MCP connectors for Claude, installable from the Claude directory. Both are marketed mainly for reporting but also list **write** actions (create/edit/pause, with new campaigns paused), so read-only has to be configured rather than assumed. Windsor's guide names two ways to connect Meta to Claude: Meta's official connector, or Windsor. **2 VENDOR src**: [Supermetrics Meta Ads MCP](https://supermetrics.com/mcp/meta-ads-mcp), [Windsor.ai docs](https://windsor.ai/documentation/mcp/meta-ads/) (snippet). Porter Metrics, Adzviser ([AI Break substack](https://theaibreak.substack.com/p/tutorial-replace-your-5k-ads-agency), snippet) and Funnel play similar roles.

**E. Claude Code skills, plugins and subagents (layer on top of the routes above)**
- **claude-ads → "Paid Ads" v3.0.0** (AgriciDaniel, MIT, ~11.7k stars): plugin for Claude Code, Codex and claude.ai. Meta is a "Tier 1" scored platform with **7 scored Meta controls**, including creative fatigue and MER/nCAC math. It is **read-only by default**, and live changes need approval, a diff preview and rollback checks. Install with `/plugin install paid-ads --marketplace agricidaniel/claude-ads`. [GitHub](https://github.com/AgriciDaniel/claude-ads) (fetched).
- **YSY-99/meta-ads-api-field-guide** (~20 stars): a `meta-ads` skill that enforces "10 hard rules" and a Research→Synthesis→Implementation→Verification workflow with an approval gate. It ships **3 subagents** (read-only `meta-ads-auditor`, `meta-ads-creative-analyst` for fatigue and winners, and `meta-ads-campaign-architect`, which stops at the approval gate) and **hooks**: `enforce-paused.py` (PreToolUse; blocks any create that isn't PAUSED) and `log-api-write.sh` (audit trail). [GitHub](https://github.com/YSY-99/meta-ads-api-field-guide) (fetched).
- **media-buyer-kit** (MIT, 0 stars, brand-new): `/media-buyer:audit|diagnose|structure|hooks|client-report|naming`. A stdlib Python script (`mb.py`) does all the math so the numbers are deterministic, and Claude interprets the output. [GitHub](https://github.com/diegolimafernandes07-rgb/media-buyer-kit) (fetched).
- **claude-media-buyer** (MIT, 0 stars): an end-to-end pipeline of ideas → video (Remotion, Kling, Seedance) → Pipeboard launch → pause/budget rules "written as tested code" → weekly claude-ads audit plus a "twice-a-day check." Nothing spends until the user types "turn it on." It was "Tested end to end on a fake ad account, not yet on a live one." [GitHub](https://github.com/PlasmaLemur88/claude-media-buyer) (fetched).
- Other skill packs found on GitHub: Ryze-AI-Adgent/meta-ads-skills (audits, fatigue, overlap, A/B; VENDOR); Ryze facebook-ads-mcp (budget pacing, **placement reports**, Pixel/CAPI checks); Varnan-Tech/meta-ads-skill; Turbo-Academy/gestor-trafego-turbo (Portuguese, 13 skills); growthmodo instinct-plugin; gfsaaser24/meta-ads-cli (a skill wrapping Meta's CLI); fdarkaou/ad-factory. [GitHub search](https://github.com/search?q=claude+code+meta+ads&type=repositories).

### Inferences
- The center of gravity shifted after April 2026 from Pipeboard and DIY servers toward Meta's first-party MCP and CLI. Pipeboard is still widely used, though, because (a) the official MCP rolled out account by account (`is_ads_mcp_enabled`), (b) agencies want multiple platforms in one server, and (c) many tutorials and repos were written against Pipeboard before Meta's server existed.
- The 29→91/95 tool-count conflict is most likely a timeline effect (launch count vs. after the July/October expansions), not an error by one side. I could not confirm this against Meta's live docs.
- "Claude Code + Meta" in practice is usually **MCP or CLI for live data and writes, plus a skill/CLAUDE.md layer for rules**, with deterministic scripts doing the metric math. Several independent repos converge on this split.
- Permission scoping works on three layers: OAuth choice of accounts and read vs read+write, Claude's per-tool "Needs approval"/"Blocked" settings, and Meta's server-side rules (limited availability).

### Gaps
- I could not fetch Meta's live MCP docs to confirm the current tool count, exact OAuth scopes, or whether `ads_mcp_management` is requested automatically in the no-developer-app flow.
- No authoritative Meta statement on MCP-specific rate limits (as distinct from Marketing API BUC limits) was found.
- The Ads CLI package name and install command conflict across third-party guides and are unverified against Meta's docs.
- The Ad Library API's coverage limits (political/issue ads vs. all ads) were not verified in this session. Practitioners claim the Marketing API does not expose Ad Library content (see Section 2).

## 2. Which workflows recur across independent practitioners

### Takeaway
The most-repeated workflows, roughly in order of corroboration:
1. Scheduled account audits and health checks (weekly most common, some daily or twice-daily).
2. Kill/scale/hold verdicts with explicit numeric thresholds.
3. Creative-fatigue detection (CTR decay vs. the ad's own baseline, split by frequency).
4. Hook/copy/creative ideation and batch generation, often seeded by competitor Ad Library scraping through Apify.
5. Building campaigns in PAUSED state for human launch.
6. Client/stakeholder reporting.
7. Pixel/CAPI diagnostics.

Naming/UTM hygiene and breakdown analysis appear but are thinly corroborated. Landing-page analysis was barely documented.

### Cited Findings
- **Scheduled audits / health checks: 7+ src.**
  - claude-media-buyer: weekly claude-ads audit plus twice-daily checks ([GitHub](https://github.com/PlasmaLemur88/claude-media-buyer), fetched).
  - media-buyer-kit `/audit`: 0–100 score, wasted spend, learning-phase fragmentation, fatigue, hooks, naming ([GitHub](https://github.com/diegolimafernandes07-rgb/media-buyer-kit), fetched).
  - YSY-99 read-only auditor subagent run per account in parallel ([GitHub](https://github.com/YSY-99/meta-ads-api-field-guide), fetched).
  - Mike Futia: CSV audit "in under 5 minutes" ([X](https://x.com/mikefutia/status/2044085027861082544), snippet, self-promo).
  - Apogee: a **Monday routine** comparing the last 7 days vs. the prior 7, then preparing pauses and budget changes through an ads MCP ([apogee.ad](https://www.apogee.ad/en/blog/claude-code-marketing/), snippet, VENDOR).
  - Doop: a weekly loop via a cloud routine or **`claude -p` from cron**, where new ads start paused ([doop.design](https://doop.design/blog/automate-meta-ads-claude-agent), snippet, VENDOR).
  - Stratega: weekly kill/scale check on a €750/month account using "Claude Code, two API connections, and one markdown file" ([stratega.co](https://stratega.co/blog/ai-media-buyer-claude-code/), snippet).
- **Kill / scale / fix verdicts with explicit thresholds: 5 src.**
  - media-buyer-kit: KILL/SCALE/FIX/HOLD/WAIT plus the funnel stage at fault (CPM vs CTR vs CVR). Its example kills when CPA ≥2.5× target after 7.4× target CPA in spend, and scales when CPA is 54% of target on 25 results ([GitHub](https://github.com/diegolimafernandes07-rgb/media-buyer-kit), fetched).
  - Giorgio Liapakis experiment: pause at $6 CPL, scale at $3 ([giorgio.co](https://www.giorgio.co/blog/meta-ads), snippet) [pre-Jun-2026].
  - Mike Futia: creative tool giving kill/scale by TOF/MOF/BOF ([X](https://x.com/mikefutia/status/2048123724612948042), snippet).
  - adlibrary.com: rule of thumb "spent enough to prove itself, did not convert = kill," with the decision left to a human ([adlibrary](https://adlibrary.com/posts/run-paid-ads-from-claude-code), snippet, VENDOR).
  - Stratega (above).
- **Creative fatigue detection: 6 src, mostly tools.**
  - YSY-99 creative-analyst subagent ([GitHub](https://github.com/YSY-99/meta-ads-api-field-guide)).
  - claude-ads creative-fatigue analysis ([GitHub](https://github.com/AgriciDaniel/claude-ads)).
  - Konquest fatigue detection with auto-refresh ([GitHub](https://github.com/brandu-mos/konquest-meta-ads-mcp)).
  - Ryze meta-ads-skills (VENDOR).
  - Motion connector: "spots declining creatives" ([claude.com](https://claude.com/marketplace/connectors/motion)).
  - A practitioner template compares each ad's **CTR vs. its own launch week**, using **~30% drop** as a placeholder, and uses **frequency** to separate creative fatigue from audience saturation, noting that thresholds need per-account tuning ([alexaiupdates substack](https://alexaiupdates.substack.com/p/how-to-turn-claude-into-your-meta) / [jon4growth substack](https://jon4growth.substack.com/p/the-ai-native-paid-ads-system), snippet; which of the two holds the 30% figure is not verified).
  - Anecdote: a SaaS lead-gen advertiser "saved an estimated 15% of monthly ad spend by catching fatigue two days earlier" (single anecdote, VENDOR blog; see Section 4).
- **Competitor research via Meta Ad Library → Apify → Claude: 5 src.**
  - thepromptwarrior says Meta's API doesn't expose Ad Library content, so it uses Apify's scraper, described as much faster than letting Claude drive a browser ([thepromptwarrior, 2026-05-23](https://www.thepromptwarrior.com/p/my-claude-code-now-manages-my-meta-ads), snippet) [pre-Jun-2026].
  - A Claude Code skill wraps Apify and needs an Apify token ([MCP Market](https://mcpmarket.com/tools/skills/meta-ad-scraper)).
  - A scheduled actor per competitor page ID diffs ad archive IDs to find new ads and exposes them to Claude via Apify's MCP ([get-ryze](https://www.get-ryze.ai/blog/meta-ads-library-mcp), VENDOR).
  - Adspirer and Motion connectors offer Ad Library research ([claude.com](https://claude.com/marketplace/connectors/adspirer-social-ads)).
  - Apify actors extract first-3-second hooks and voiceover scripts ([Apify fraserlabs](https://apify.com/fraserlabs/meta-ad-library-scraper)).
  - Caveat repeated by sources: "winning ad" = long-running or reused creative, which is a proxy, not a measured result.
- **Hook / copy / creative generation and batch production: 5 src.**
  - media-buyer-kit `/hooks`: a matrix of angles × hook types × formats, plus scripts ([GitHub](https://github.com/diegolimafernandes07-rgb/media-buyer-kit)).
  - claude-media-buyer: Claude reads past ads and writes new ones; video via Remotion, Kling and Seedance ([GitHub](https://github.com/PlasmaLemur88/claude-media-buyer)).
  - thepromptwarrior: ad creation and publishing from Claude Code ([link](https://www.thepromptwarrior.com/p/my-claude-code-now-manages-my-meta-ads)).
  - Zack ("Paid Ads Specialist") on X: a 4-stage stack that produces "a FULL 20-creative meta ads batch in 5-8 hours" vs. "8-13 days" for a human pipeline. Stage 1 is "research, never ideation," done in Claude Cowork with the Meta MCP connected ([X](https://x.com/zackpaid/status/2082723870138671515), snippet, self-reported).
  - Dollar Commerce argues the opposite: Claude does static performance analysis "exceptionally well" but video ideation "still relies heavily on humans" ([dollarcommerce substack](https://dollarcommerce.substack.com/p/claude-creative-strategy), snippet).
- **Build campaigns PAUSED, human launches: 5+ src.** Meta CLI/MCP paused default (Meta dev blog, snippet); Pipeboard (fetched); Konquest (fetched); claude-media-buyer (fetched); charlieautomates "Build a Meta Campaign Without Ads Manager" ([link](https://charlieautomates.com/blog/claude-code-facebook-ads-meta-ads-mcp/), snippet). A Serprise agency post describes "create, launch and monitor, even by voice from your phone" ([serprise.agency](https://serprise.agency/en/blog/claude-code-meta-ads/), snippet, VENDOR).
- **Client / stakeholder reporting: 4 src.** media-buyer-kit `/client-report` (WoW deltas, email and chat versions); Supermetrics/Windsor/Porter connectors (VENDOR); Jen Bryan's "connect your Meta Ads to Claude and just ask" ([substack](https://jenbryan.substack.com/p/ai-task-of-the-day-connect-your-facebookmeta), snippet); AI Break's "replace your $5k ads agency" tutorial via Adzviser ([substack](https://theaibreak.substack.com/p/tutorial-replace-your-5k-ads-agency), snippet).
- **Pixel / CAPI diagnostics: 4 src, mostly tools.**
  - carljibrilsulaimanii `meta-pixel-trace.py`: breaks events down by event, browser vs. server, detection method, host/URL and day, to catch missing conversion snippets or double counting. Hourly `/stats` buckets must be summed, and `last_fired_time` lags ([GitHub](https://github.com/carljibrilsulaimanii/claude-meta-ads-api-access-without-mcp), fetched).
  - Konquest: 5 pixel/CAPI tools.
  - Adspirer connector: Meta Pixel audits.
  - Ryze facebook-ads-mcp: Pixel/CAPI checks.
  - Meta also exposes a Dataset Quality API ([Meta docs](https://developers.facebook.com/documentation/ads-commerce/conversions-api/dataset-quality-api), snippet).
- **Naming conventions / UTM hygiene: 2 src.** media-buyer-kit `/naming` (convention, linter for exports, rename suggestions, UTM template); Konquest "naming gate" that runs before any API write (both fetched).
- **Breakdown analysis (placement/age/creative): weak, 1–2 src.** Only the Ryze facebook-ads-mcp repo description mentions "placement reports" explicitly ([GitHub search](https://github.com/search?q=facebook+ads+mcp&type=repositories)). Creative-level ranking is common (see fatigue above).
- **Budget pacing / bid & budget rules: 4 src.** claude-media-buyer pause/budget rules as tested code; Konquest daily/lifetime budget governors; Ryze budget pacing skill; Apogee "prepares pauses and budget changes."
- **Campaign structure planning: 2 src.** media-buyer-kit `/structure` (ABO vs CBO vs Advantage+, budget math, 14-day test plan, pre-launch checklist); YSY-99 campaign-architect subagent.
- **Landing-page analysis:** I found no independent practitioner source describing it as a Claude Code + Meta workflow.
- Cross-platform "Ads Engineering" framing from practitioners on X: Alex Vacca, "Ads Engineering: The Complete Guide to Running Paid Media From Claude Code" ([X](https://x.com/itsalexvacca/status/2107511355062546530)); Michel Lieben, "How to run paid ads from Claude Code [mega guide]" ([X](https://x.com/MichLieben/status/2071586692092637298)). Titles only; content not retrieved, dates not verified.

### Inferences
- The independently corroborated core is **read-heavy**: audits, verdicts, fatigue, reporting and research. Write-heavy autonomy (launching, scaling) shows up mostly in vendor content and single experiments.
- Practitioners converge on **deterministic code for metrics, LLM for interpretation** (media-buyer-kit `mb.py`, claude-ads "unknown rather than guessed," claude-media-buyer "rules written as tested code"). The motivation is to avoid hallucinated numbers.
- Weekly cadence is the modal recommendation. Twice-daily checks exist, but they are paired with approval gates rather than autonomous edits.

### Gaps
- No Reddit primary threads were accessible, so practitioner sentiment on r/FacebookAds, r/PPC and r/ClaudeAI is unverified.
- Very few public write-ups give the breakdown dimensions used (placement/age/gender/region), and none describe landing-page CRO loops tied to Meta data.
- X/LinkedIn posts were visible only as titles or snippets, and their dates could not be verified.

## 3. Guardrails and failure modes reported

### Takeaway
The consensus guardrail stack:
1. Start read-only.
2. Create everything PAUSED.
3. Require human approval for any spend-affecting write (enforced via Claude tool permissions, hooks, or Meta's server-side rules).
4. Cap the size and frequency of edits to protect the learning phase.
5. Log every write.
6. Keep tokens out of chats and repos.

Reported failure modes:
- learning-phase resets from over-editing;
- rate-limit and lockout errors;
- unsafe ACTIVE defaults in some servers;
- account restrictions tied to hammering the API through unofficial wrappers (anecdotal);
- data artifacts that an LLM can misread (restatement, unique-metric windows, double-counted pixels);
- the agent lacking business context.

### Cited Findings
- **Paused-by-default creation: 8 src.** Meta CLI/MCP ([Meta dev blog](https://developers.facebook.com/blog/post/2026/04/29/introducing-ads-cli/), snippet; [contextbolt](https://contextbolt.com/blog/meta-ads-mcp/), snippet); Pipeboard; Konquest; media-buyer-kit; YSY-99 hook; Windsor; AdWhispr; Supermetrics. **Contradiction:** YSY-99 warns "Most MCP servers let you create ads with `status: "ACTIVE"` by default" ([GitHub](https://github.com/YSY-99/meta-ads-api-field-guide), fetched). This probably reflects older or DIY servers.
- **Paused ≠ read-only:** Meta's official MCP can create campaigns, ad sets and ads, so read-only must be enforced via OAuth scope, Claude tool settings or rules, not assumed. **2 src**: [jon4growth / alexaiupdates search set](https://jon4growth.substack.com/p/the-ai-native-paid-ads-system) (snippet); [Supermetrics MCP](https://supermetrics.com/mcp/meta-ads-mcp) (snippet).
- **Claude-side control:** set create/edit/activate tools to "Needs approval" or "Blocked." Once connected, Claude can change budgets, edit live ads and turn campaigns on. **2+ src (VENDOR guides)**: [Vaizle](https://insights.vaizle.com/how-to-connect-facebook-ads-to-claude-using-meta-ads-mcp/), [skaler.app](https://skaler.app/blog/how-to-connect-meta-ads-mcp-claude) (snippet).
- **Meta-side agent rules ("agent controls"):**
  - Rules deny a specific agent action on a specific ad account or catalog. Examples: cap budget increases (e.g., above X%), block targeting or creative edits, block pause/activate.
  - They are manageable via Marketing API endpoints under `ads-api.facebook.com/v25.0`. Writes are idempotent and there is **no batch endpoint** (one call per rule per asset).
  - Rules are in **limited availability**: non-enrolled businesses get error code 10 (ad account) or HTTP 403 (catalog).

  **1 primary src**: [Meta dev docs – Rules best practices](https://developers.facebook.com/documentation/ads-commerce/ads-ai-connectors/ads-mcp-server/ads-mcp-server-rules-best-practices) (snippet); corroborated by the [Meta dev blog 2026-07-16](https://developers.secure.facebook.com/blog/post/2026/07/16/meta-ads-mcp-server/) (snippet).
- **Billing spending limit as a backstop** (ads stop when the limit is hit). **1 src**: [setup-guide search set](https://www.enrichlabs.ai/blog/meta-ads-mcp) (snippet).
- **Read-only first, staged rollout: 5 src.**
  - claude-ads read-only by default (fetched).
  - carljibrilsulaimanii read-only scripts (fetched).
  - Moburst: phase 1 read-only summaries, phase 2 supervised pauses and schedule edits ([moburst](https://www.moburst.com/blog/meta-ads-mcp-connect-ai-agents-to-your-ad-account/), snippet, VENDOR).
  - Guides suggest **~2 weeks** of read-only operation compared against Ads Manager, or **~30 days** ([soku](https://soku.ai/blog/meta-ads-mcp-guide), [superscale](https://superscale.ai/learn/how-to-automate-meta-ads-ai-agents), snippet, VENDOR). The windows conflict.
  - "Start with read-only and one ad account" ([jon4growth](https://jon4growth.substack.com/p/the-ai-native-paid-ads-system), snippet).
- **Human approval / diff / rollback: 5 src.**
  - claude-ads: approval, diff preview, rollback checks, capability flag.
  - Konquest: "operator confirms every write, every activation, every budget change"; execution journal for rollback.
  - claude-media-buyer: "turn it on" and "read each report before you approve it."
  - media-buyer-kit: no write without explicit approval.
  - YSY-99: approval gate in the RSIV workflow.

  All fetched.
- **Hooks as hard enforcement:** a PreToolUse hook blocks non-PAUSED creates, and a logging hook audits every write. **1 src**: [YSY-99](https://github.com/YSY-99/meta-ads-api-field-guide) (fetched). A related agency recipe has Claude check whether an ad set is in learning before any write, with a lock that expires when learning ends or after 7 days ([adlibrary workflows](https://adlibrary.com/posts/meta-ads-mcp-adlibrary-workflows), snippet, VENDOR).
- **Learning-phase resets from agent edits.** Meta's Help Center: a significant edit = pausing an ad set or changing its optimization event, audience or creative. Bid strategy or budget changes "may also be significant… depending on magnitude." Learning exit ≈ **50 optimization events in the week after the last significant edit**. [Meta – Last Significant Edit](https://www.facebook.com/business/help/942374239243867); [Meta – About learning limited](https://en-gb.facebook.com/business/help/269269737396981) (snippet).
  - **The "20%" rule is folklore with only partial official backing.** YSY-99 states ">20% silently resets your Learning Phase" as fact. The only Meta doc found with a 20% figure is a **game ads (click-to-play)** developer page recommending ≤20%/day ([Meta dev – click-to-play budget](https://developers.secure.facebook.com/documentation/games/acquire/click-to-play-ads/budget), snippet). Other vendor guides give "more than ~once per day" as the risk ([search set](https://superscale.ai/learn/how-to-automate-meta-ads-ai-agents), snippet). **Conflicting thresholds, 3+ src.**
  - YSY-99 recommends **duplicating the ad set instead of editing** creative, audience or bid strategy (fetched).
  - Several sources stress that **automated edits reset learning exactly as manual edits do** and that generic MCP servers have no learning-phase awareness ([adamigo](https://www.adamigo.ai/blog/meta-ads-mcp-facebook-ads-automation-ai-guardrails-ad-account), [gomarble](https://www.gomarble.ai/ai-tools/how-to/facebook-ads-automation/), snippet, VENDOR).
- **Rate-limit and lockout failures:** budget-edit lockout (5+ budget changes/hour → 60-min lock, subcode 1487225), SDK pagination tripping limits, the one-edit-per-30-seconds per-object limit, and 80004 / 613-5044001 throttling. **2 src** (Meta docs + YSY-99) as above.
- **Account bans / restrictions (anecdotal, mostly VENDOR).**
  - Meta's help text reportedly says a ban is "unlikely… simply for using" the official ads MCP.
  - Reddit anecdotes cited second-hand: "claude code was hammering the API too fast and tripped their fraud detection," and a reported permanent ban after granting Claude Code write access.
  - Meta's Terms bar automated access without permission.
  - Risk factors named: unofficial wrappers, raw tokens, bulk changes without rate limiting, no human approval on writes.
  - A disabled account cannot be reached by any API token, so recovery is an appeal.

  **6 src, all VENDOR, with no primary Reddit or Meta source verified**: [blend-ai](https://blend-ai.com/mcp/learn/will-mcp-suspend-meta-ads-account), [Porter Metrics](https://portermetrics.com/en/tutorial/meta-ads-mcp-ban/), [adside](https://www.adside.ai/blog/meta-ads-mcp-without-getting-banned), [anry.io](https://anry.io/blog/will-connecting-ai-get-my-ad-account-banned), [tofuads](https://tofuads.com/resources/ai-agent-ad-account-ban-meta-google), [hyperfx](https://www.hyperfx.ai/blog/will-connecting-claude-to-meta-ads-ban-account-2026) (all snippet). Digiday separately notes that Claude Code "has been flagged in online discussions as being potentially problematic to Meta campaigns," with no confirmed link ([Digiday](https://digiday.com/marketing/meta-opens-its-ad-ecosystem-to-third-party-ai-tools/), snippet). **Independent trade-press mention: 1.**
- **Token security: 4 src.**
  - claude-ads: never paste keys; use env vars, keychain or a secret manager; keep exports out of Git.
  - carljibrilsulaimanii: revoke via Business Integrations → Remove, because "generating a new token doesn't cancel the old one"; `.gitignore` tokens.
  - armavita-meta-ads-mcp: token redaction.
  - Konquest: `appsecret_proof`.

  Fetched or GitHub-search.
- **Hallucinated / misread metrics: mitigation-focused, 3 src.**
  - Deterministic Python math (media-buyer-kit).
  - Missing data reported as "unknown," and scoring only when ≥60% evidence coverage (claude-ads).
  - Data traps: ~28-day restatement, unique metrics over long windows, pixel double counting (carljibrilsulaimanii, YSY-99).

  I found **no documented first-hand incident** of an agent inventing a Meta metric. The risk is asserted, not case-studied.
- **Context blindness:** "Claude can summarize a week. It doesn't know that CPA jumped because a creator posted the discount code on Reddit." **1 src** (practitioner guide, [ad-radar.dev](https://ad-radar.dev/blog/claude-for-media-buyers) or [get-ryze](https://www.get-ryze.ai/blog/media-buyers-guide-to-claude), snippet; exact attribution between the two not verified).
- **Industry skepticism:** agency leads in Digiday called the connector a time-saver. A Markacy executive doubted that AI APIs improve optimization because "Meta's own algorithm stays dominant." eMarketer's Jacob Bourne called it "an opening up, but… also a subtle lock-in move." [Digiday](https://digiday.com/marketing/meta-opens-its-ad-ecosystem-to-third-party-ai-tools/) (snippet).

### Inferences
- Defense in depth is the norm among the more careful builders: Meta rules (server-side) + Claude permissions (client-side) + hooks (tool-call layer) + skill rules (prompt layer) + spend limit (billing).
- The documented ban risk concentrates on **unofficial, high-frequency write automation**. Moving to Meta's first-party MCP is widely recommended as the lower-risk path, but that advice comes mainly from vendors and the evidence is anecdotal.
- Because Meta publishes no numeric cutoff for "significant" budget edits, agent rules should be conservative and configurable rather than hard-coding 20% as truth.

### Gaps
- No primary Reddit or forum threads on bans were retrievable. I found no Meta statement quantifying ban risk from MCP or CLI use.
- No public post-mortem of an agent hallucinating metrics or making a runaway budget change on a live account.
- Whether Meta's agent-control rules have left "limited availability" by Dec 2026 is unknown.

## 4. Measured outcomes reported (time saved, CPA/ROAS) and their credibility

### Takeaway
There are no rigorous, independently verified outcome studies. The best-documented public experiment (Giorgio Liapakis: $1,500 of autonomous Claude Code spend, January 2026) **missed its CPL target by ~2.4×**, and the creator named creative as the bottleneck. The headline gains that circulate (90% less manual work, +22% ROAS, +15% ROAS, "$2K into $15K") are vendor claims with untraceable or self-interested sources. Time-savings claims (5-minute audits, 20-creative batches in 5–8 hours) are plausible but self-reported.

### Cited Findings
- **Giorgio Liapakis autonomous experiment [pre-Jun-2026, Jan 2026].** $1,500 budget with full account control; one daily command; the agent decided what to create, pause or scale. The target was a newsletter CPL under $2.50.
  - Result: ~$1,493 spent, **243 leads, $6.05–$6.14 CPL**. The author calls it a failure against the target.
  - Thresholds (pause at $6, scale at $3) prevented runaway spend.
  - Restricting the agent to text-to-image creative (no faces or creator content) was named the bottleneck.
  - Technically.dev calls the results "directional, not definitive."

  **1 experiment, 2–3 write-ups** (likely the same author across outlets): [giorgio.co](https://www.giorgio.co/blog/meta-ads), [Medium – result](https://medium.com/@giorgioliapakis/experiment-result-heres-what-happens-when-you-give-claude-code-1-500-to-run-meta-ads-bb880d65363c), [technically.dev](https://technically.dev/posts/claude-code-autonomous-ad-campaign) (snippet).
- **"90% reduction in manual operational work"** (auditing, reporting), attributed to an "Advolve case study," with a sibling claim of +15% ROAS for managed clients. Both trace to the same vendor-reported case. **VENDOR, 2 pages, 1 origin**: [stormy.ai](https://stormy.ai/blog/meta-ads-automation-claude-code-2026), [mcpplaygroundonline](https://mcpplaygroundonline.com/blog/automate-meta-ads-claude-ai-mcp) (snippet).
- **"22% higher ROAS"** for AI-automation adopters, attributed to an unlinked "Meta Internal Study." **VENDOR, 1 publisher**: [stormy.ai](https://stormy.ai/blog/maximizing-creative-velocity-claude-code-meta-ads) (snippet). Unverifiable.
- **"$2K into $15K"**: agency blog headline ([digicuratoragency](https://blog.digicuratoragency.com/run-meta-ads-with-claude-code/), snippet, VENDOR). Methodology not retrieved.
- **SaaS lead-gen saved ~15% of monthly spend by catching fatigue two days earlier**: single anecdote, VENDOR blog (search set, snippet). Estimate only.
- **Time savings, self-reported:**
  - Zack: a 20-creative batch in 5–8 h vs. 8–13 days ([X](https://x.com/zackpaid/status/2082723870138671515)).
  - Mike Futia: full account audit "in under 5 minutes" ([X](https://x.com/mikefutia/status/2044085027861082544)).
  - Agency leads quoted by Digiday call the connector a time-saver ([Digiday](https://digiday.com/marketing/meta-opens-its-ad-ecosystem-to-third-party-ai-tools/)).

  **3 src**, all unquantified or self-interested.
- **Unproven-on-live disclaimers:** claude-media-buyer was "tested end to end on a fake ad account, not yet on a live one." media-buyer-kit uses a fictional dataset. Konquest claims "production-tested across 37+ client campaigns" (VENDOR, no outcomes). All fetched.

### Inferences
- What the evidence supports is **analyst-time compression** (audits, reports, creative research), not performance lift. Performance claims are either vendor-sourced or, in the one transparent experiment, negative.
- When cross-validating YouTube claims of big ROAS or CPA wins, treat them as unverified unless they show account-level before/after data with spend, attribution window and time period.

### Gaps
- No controlled or holdout comparison (agent-managed vs. human-managed) was found.
- No source quantifies the cost of agent mistakes (e.g., spend wasted by a bad automated change).

## 5. How practitioners structure automation to fit Meta's algorithm (few edits, consolidation, creative volume)

### Takeaway
The recurring design:
1. The agent observes on a schedule (usually weekly) and **proposes**. A human approves a small number of edits.
2. Prefer **new creative and duplicated ad sets over editing live ones**.
3. Keep budget changes small and infrequent, and never edit ad sets that are still in learning.
4. Avoid fragmented structures that starve ad sets of the ~50 weekly conversions they need.
5. Put the agent's leverage into **creative research and volume**, which practitioners see as the remaining bottleneck, rather than micro-optimizing bids and audiences that Meta's automation already handles.

### Cited Findings
- **Few edits / learning-aware writes: 4 src.**
  - Meta's official definitions of significant edits and the ~50-events exit (Help Center, above).
  - YSY-99: duplicate instead of editing creative, audience or bid; ≤4 budget changes/hour/ad set (fetched).
  - adlibrary: learning-phase lock before any write, expiring at learning exit or after 7 days (snippet, VENDOR).
  - Guides warning that restructuring too often resets learning ([stormy/adlibrary search set](https://stormy.ai/blog/claude-code-meta-ads-automation-playbook), snippet, VENDOR).
- **Consolidation: 3 src.**
  - media-buyer-kit's audit scores "learning-phase fragmentation" (15 of 100 points) and its `/structure` skill compares ABO, CBO and Advantage+ (fetched).
  - PPC Land reports Meta saying ad sets under 50 weekly conversions **cost 28% more per purchase** ([PPC Land](https://ppc.land/meta-says-ad-sets-under-50-weekly-conversions-cost-28-more-per-purchase/), snippet).
  - YSY-99 notes legacy ASC/AAC retirement and `migrate_to_advantage_plus`, pushing toward Advantage+ structures (fetched).
- **Creative volume as the lever: 4 src.**
  - Liapakis names creative as the bottleneck.
  - Zack's batch pipeline is "research, never ideation" first.
  - claude-media-buyer automates video production.
  - adlibrary describes a "100 ads/week pipeline" ([adlibrary](https://adlibrary.com/posts/meta-ads-creative-testing-automation), snippet, VENDOR).
  - Counterpoint: Dollar Commerce says video ideation still relies on humans ([substack](https://dollarcommerce.substack.com/p/claude-creative-strategy), snippet).
- **Cadence: 5 src.** Weekly (claude-ads in claude-media-buyer, Apogee Monday 7-vs-7, Doop weekly cron, Stratega weekly) vs. twice-daily checks (claude-media-buyer). Read-only dailies are fine, and the writes are what get throttled. All cited above.
- **Agent proposes, human disposes, because Meta's algorithm dominates:** agency voices in Digiday said Meta's algorithm stays dominant and that the most valuable agentic functions are the ones Meta is least likely to open ([Digiday](https://digiday.com/marketing/meta-opens-its-ad-ecosystem-to-third-party-ai-tools/), snippet). adlibrary keeps kill/scale as a human decision (snippet).
- **Rules as code rather than LLM judgment: 3 src.** claude-media-buyer ("pause and budget rules written as tested code"); media-buyer-kit (one-number thresholds in `mb.py`); Liapakis's fixed pause/scale CPL thresholds. All cited above.

### Inferences
- A defensible blueprint drawn from the converging sources:
  - Read-only MCP or CLI for data, with deterministic scripts for KPIs.
  - A weekly audit producing a ranked change list.
  - A learning-phase check and a change budget (at most N edits per week, small budget steps).
  - Writes only after approval, created PAUSED.
  - Creative pipeline: Ad Library research → hooks → batch.
  - Meta-side rules and a billing limit as backstops.
- The tension between "twice-daily checks" and "few edits" resolves by separating monitoring frequency (can be high) from edit frequency (should be low).

### Gaps
- Meta has published no numeric guidance on how often an external agent should edit, or on budget-step size for non-game ads.
- No practitioner A/B evidence compares agent-driven consolidation vs. fragmentation outcomes. The algorithm-internals evidence is covered by another researcher.
