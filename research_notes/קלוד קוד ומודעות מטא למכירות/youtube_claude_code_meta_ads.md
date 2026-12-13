# YouTube videos (2026-06-13 to 2026-12-13) on Claude Code + Meta Ads Manager for performance marketing

> **Method and limits. Read this first.**
> - `www.youtube.com`, `videohighlight.com`, `bencorde.com`, `lasnoticiasdelaia.com` and every other non-allowlisted host returned DNS failures from WebFetch. This session's network allowlist contains only `www.instagram.com` plus package registries.
> - So **no video page, transcript or comment section was read directly.** Everything below comes from web-search result pages. The search engine shows YouTube titles, description snippets and relative "age" metadata ("about N days ago"), and it summarises creator blog posts, news articles and course pages that embed or describe the videos.
> - **What I could see for each video:** title, description snippet, and sometimes a date or chapter list from a companion page. **What I could not see:** on-screen demos, exact view counts, transcripts and comments, with one exception. A comment on an out-of-window video was paraphrased in a search summary and is cited below.
> - **How dates were verified.** "Exact" means an explicit calendar date appeared in the search metadata or on a companion page. "Approx." means the date was worked back from a relative age ("~N days ago") counted from 2026-12-13. Allow roughly ±7 days, because the crawl date is unknown.
> - To verify these properly (exact upload date, views, length, on-screen workflow), `www.youtube.com` would have to be added to the session's allowed network hosts and the pages fetched again.
> - All numbered findings below are from search results run on 2026-12-13.

## Q1. Which videos in the window really show Claude Code with Meta Ads, and what are their publish dates?

### Takeaway
Five in-window videos fit the scope:
- **V1** (Benjamín Cordero): exact date, 2026-10-18.
- **V2** ("Claude Ads Explained", Agrici Daniel): exact date, 2026-10-16. The YouTube URL was not obtained.
- **V3, V4, V5:** dates are approximate, from relative ages.

Only V1, V2 and V5 have a named creator that I could confirm. The channels behind V3 and V4 are unknown, so I cannot prove that all five are independent. Two more candidates (V6, V7) are in the window but probably use Claude chat or claude.ai rather than Claude Code, or have unclear content, so they are listed but not counted. Many of the strongest-ranking "Claude Code + Meta Ads" videos turned out to be from March to May 2026, just before the window. That spike followed Meta's official Ads MCP/CLI release on 2026-04-29.

### Cited Findings

#### In-window videos counted toward the 5

**V1 - "META ADS con CLAUDE: Curso Completo en Español (2026)"**
- **Channel / creator:** Benjamín Cordero, a Chilean creator.
- **URL:** https://www.youtube.com/watch?v=rVnDx6aTovg
- **Publish date: 2026-10-18 (exact).**
  - The search metadata for the YouTube listing gave "uploaded October 18, 2026" ([YouTube listing](https://www.youtube.com/watch?v=rVnDx6aTovg)).
  - The creator's course page says it was published on his channel on 18 Oct 2026 ([bencorde.com](https://bencorde.com/blog/curso-meta-ads-claude-code/)).
- **Length:** "más de 3 horas, 11 módulos y 7 proyectos" according to the YouTube description ([YouTube](https://www.youtube.com/watch?v=rVnDx6aTovg)). One course listing gives "3 h 09 min · 11 módulos + bonus" ([bencorde.com recursos](https://bencorde.com/recursos/)).
- **Views:** not visible. For channel-reach context, his separate general "Claude Code 2026" course passed 1M views by mid-October 2026 ([FayerWayer, 2026-10-19](https://www.fayerwayer.com/internet/2026/10/19/curso-de-claude-code-en-espanol-creado-por-chileno-supera-el-millon-de-vistas/); [Duplos](https://duplos.cl/tecnologia/benjamin-cordero-youtube-curso-ia-claude/282550/2026/10/14/)). That view count belongs to a different video.
- **Content, based on the description and companion pages, not a transcript:**
  - Pitched as "Meta Ads apalancado en Claude Code, desde cero y sin programar" (Meta Ads driven by Claude Code, from scratch, with no programming) ([YouTube](https://www.youtube.com/watch?v=rVnDx6aTovg)).
  - Its core build is a "Marketing Machine" inside Claude Code that connects business context, ad production and results review ([bencorde.com](https://bencorde.com/blog/curso-meta-ads-claude-code/)).
  - The syllabus covers campaigns, "anuncios modulares" (modular ads), graphics made with Higgsfield, and "un juez que revisa resultados" (a judge agent that reviews results) ([bencorde.com](https://bencorde.com/blog/curso-meta-ads-claude-code/)).
  - Chapter markers include Welcome at 3:16, "Marketing Machine en Claude Code" at 43:00 and Higgsfield graphics at 1:53:56 ([bencorde.com](https://bencorde.com/blog/curso-meta-ads-claude-code/)).
  - It is aimed at beginners, and viewers are invited to work on their own real ad account ([Las Noticias de la IA](https://lasnoticiasdelaia.com/aprende-a-dominar-meta-ads-con-el-nuevo-curso-completo-de-benjamin-cordero-en-espanol-para-2026/)).
  - Access to the full video requires leaving an email on the course page ([bencorde.com](https://bencorde.com/blog/curso-meta-ads-claude-code/)).
  - Related: his general Claude Code course includes a project character "Matías, el media buyer" that connects creative generation, Meta and a reusable procedure ([bencorde.com/cursos/claude-code](https://bencorde.com/cursos/claude-code/)). That course is a separate video and its date was not verified.
- **Shown vs. claimed:** I could not establish what is demonstrated on screen. No numeric results are claimed in the material I could read.

**V2 - "Claude Ads Explained: Let Claude Code check your Ad Accounts"**
- **Channel / creator:** Agrici Daniel, author of the open-source `claude-ads` plugin. The channel name is inferred from the companion post and was not seen on YouTube.
- **URL:** not obtained. The video is listed on [claude-ads.md](https://claude-ads.md/blog/how-to-use-claude-ads) and [agricidaniel.com](https://agricidaniel.com/).
- **Publish date: 2026-10-16 (exact).** The companion post, dated 2026-10-17, lists the video as "8:10, published 2026-10-16" and tied to the v2.1.0 release on 2026-10-16 ([claude-ads.md blog](https://claude-ads.md/blog/how-to-use-claude-ads)).
- **Length:** 8:10.
- **Views:** not visible.
- **Content, based on the companion post and project docs, not a transcript:**
  - A Claude Code plugin audits ad accounts across 12 platforms using slash commands such as `/ads audit all` and `/ads meta` (full Meta FB/IG audit) ([agentsroom.dev](https://agentsroom.dev/blog/claude-ads-skill-ai-advertising-audit); [adadvisor.ai](https://adadvisor.ai/blog/what-is-claude-ads)).
  - Each check returns pass, fail, unknown or not-applicable, and it is read-only by default ([adadvisor.ai](https://adadvisor.ai/blog/what-is-claude-ads); [GitHub](https://github.com/AgriciDaniel/claude-ads)).
  - Meta creative-fatigue diagnostics are a "Tier 1" feature ([GitHub](https://github.com/AgriciDaniel/claude-ads)).
  - The v2.1.0 video shows a "Cockpit" preview. The post says the demo uses precomputed content and that the live audit runs in Claude Code ([claude-ads.md blog](https://claude-ads.md/blog/how-to-use-claude-ads)). That makes it a partly staged demo.
  - **Conflict on data access.** The official docs say the tool analyses exports, screenshots or pasted metrics and never asks for ad-account credentials ([claude-ads.md docs](https://claude-ads.md/docs)). Third-party write-ups describe direct API access ([jonathansblog](https://jonathansblog.co.uk/how-claude-code-is-replacing-ad-agencies-250-automated-ad-audit-checks-across-7-platforms)).
  - Check counts differ between sources: 186, 225+ and 250+ depending on version ([GIGAZINE](https://gigazine.net/gsc_news/en/20260301-claude-ads/); [claude-ads.md](https://claude-ads.md/)).
  - Version 3.0.0, released 2026-12-01, renamed the plugin to `paid-ads` ([adadvisor.ai](https://adadvisor.ai/blog/what-is-claude-ads)).
- **Caveat:** this is the tool author demoing his own product.

**V3 - "Automating Meta Ads with Claude Code & Higgsfield"**
- **Channel / creator:** Craig Hewitt. The search snippet names him. He is the Castos founder, and his YouTube channel teaches Claude Code ([Startups for the Rest of Us](https://www.startupsfortherestofus.com/episodes/episode-809-what-i-learned-diving-into-a-i-for-100-days-with-craig-hewitt)).
- **URL:** https://www.youtube.com/watch?v=xSnLeB_m-GQ
- **Publish date: approx. 2026-09-05.** Search age metadata said "about 99 days ago" ([YouTube](https://www.youtube.com/watch?v=xSnLeB_m-GQ)).
- **Length / views:** not visible.
- **Content (snippet only):** "walks through the exact process of building AI-generated video ads using Claude Code and Higgsfield" ([YouTube](https://www.youtube.com/watch?v=xSnLeB_m-GQ)). I could not tell whether it connects to Ads Manager or the API to publish or analyse, or only produces creative.
- **Shown vs. claimed:** unknown. No numbers were visible.

**V4 - "How to Connect Claude Code to Your Facebook Ads Account (Safely)"**
- **Channel / creator:** unknown; not shown in the snippets.
- **URL:** https://www.youtube.com/watch?v=puz8lAWbVwg
- **Publish date: approx. 2026-11-11.** Search age metadata said "about 32 days old" ([YouTube](https://www.youtube.com/watch?v=puz8lAWbVwg)).
- **Length / views:** not visible.
- **Content (description snippet):**
  - Shows how to connect Claude Code to a Meta ads account "the safe way".
  - Claude Code reads spend, results and every campaign but **cannot change ads**, which makes it a read-only setup ([YouTube](https://www.youtube.com/watch?v=puz8lAWbVwg); search summary).

**V5 - "Claude now plans, builds, and runs all my meta ads (here's how)"**
- **Channel / creator:** unknown.
- **URL:** https://www.youtube.com/watch?v=gkRSUXD-HuM
- **Publish date: approx. 2026-11-04.** Search age metadata said "about 39 days ago" ([YouTube](https://www.youtube.com/watch?v=gkRSUXD-HuM)).
- **Length / views:** not visible.
- **Content (description snippet):** the creator will "plan, build and launch an entire META / Facebook ads campaign using claude, from start to finish" ([YouTube](https://www.youtube.com/watch?v=gkRSUXD-HuM)).
- **Caveat:** the description says "Claude", not explicitly "Claude Code", so the surface may be Claude desktop with the Meta connector. It is counted as borderline-in-scope.

#### In-window candidates NOT counted (scope or content unclear)

**V6 - "How to Create an AI Agent in Claude (Step-by-Step for Beginners)"**
- **URL:** https://www.youtube.com/watch?v=AWfQgI23zlo
- **Date:** approx. 2026-11-25 ("about 18 days ago").
- **Content:** the worked example is "a Meta Ads AI agent built in Claude with three skills" ([YouTube](https://www.youtube.com/watch?v=AWfQgI23zlo)).
- **Why not counted:** it is "in Claude", probably Claude app skills rather than Claude Code.

**V7 - "Claude + Meta Ads Will Make You RICH in 2026! (Step by Step Guide)"**
- **URL:** https://www.youtube.com/watch?v=SPxfzRmzMv0
- **Date:** approx. 2026-06-18, from one search summary. It is at the very start of the window and the date is weakly verified.
- **Content:** unknown. The title is income-claim framing, and nothing shows it uses Claude Code ([YouTube](https://www.youtube.com/watch?v=SPxfzRmzMv0)).

#### Relevant videos found but OUTSIDE the window (excluded; context only)
- **"How to Launch Meta Ads With Claude Code (Meta's New Official CLI)"**
  - https://www.youtube.com/watch?v=KsO9EnKFz1k, uploaded 2026-05-22.
  - A viewer comment raises reports of ad accounts being banned after connecting Claude Code to Meta ([YouTube](https://www.youtube.com/watch?v=KsO9EnKFz1k); search summary).
- **"I Built a Full Meta Campaign in 20 Minutes With Claude Code"**
  - https://www.youtube.com/watch?v=p1VI1dlZrk0, approx. 2026-05-13 ("~214 days").
  - The creator says they managed $200M in Meta spend through their agency and packaged that experience as a Claude Code skill called "AdStack" ([YouTube](https://www.youtube.com/watch?v=p1VI1dlZrk0)).
  - Another search summary put it in March/April, so the dates conflict, but it is pre-window either way.
- **Spanish and Portuguese:**
  - "🔥🤖 Claude CODE en Meta Ads ► Método SEGURO para ANALIZAR tus campañas", 2026-05-01 ([YouTube](https://www.youtube.com/watch?v=368JQmfakVg)).
  - "Dejé de auditar Meta Ads manualmente: Cómo usar Claude Code (Código Gratis)", 2026-04-07 ([YouTube](https://www.youtube.com/watch?v=43hYND_jgLc)).
  - "Claude + Meta Ads via MCP…", 2026-04-30 ([YouTube](https://www.youtube.com/watch?v=ZclGkN8p5Nk)).
  - "Meta Ads + Claude Code: Como Conectar via MCP na Nova Liberação", late April/May ([YouTube](https://www.youtube.com/watch?v=wC7wMvQrpN4)).
- **"Claude Code just replaced your ad agency - here's how"** ([summary page](https://video-summaries.pages.dev/claude-code-just-replaced-your-ad-agency-heres-how.html)). A note on it is dated 2026-02-08 ([lilys.ai](https://lilys.ai/ko/notes/claude-for-teams-20260208/claude-code-replaced-marketing-team)), so it is probably pre-window.

#### Relevant videos with UNVERIFIED dates (could not place in or out of window)
- "How to Use Claude Code to Automate Your Meta Ads (Full Breakdown)" ([W_a14kJtPd4](https://www.youtube.com/watch?v=W_a14kJtPd4)). One summary put it around March/April.
- "How to Run Unlimited Meta Ads with Claude Code" (Short) ([1ek_V5M0PgQ](https://www.youtube.com/shorts/1ek_V5M0PgQ)).
- "How to Run Meta Ads With Claude: Connect the Meta Ads MCP (and What It Can't Replace)" ([2jHGA3XCR9U](https://www.youtube.com/watch?v=2jHGA3XCR9U)).
- "🔥 Cómo Conectar Meta con Claude Code (Método OFICIAL 2026, sin bloqueos)" ([X_ryYzBVAvo](https://www.youtube.com/watch?v=X_ryYzBVAvo)).
- "Claude for Meta Ads: Find Your Next Winning Ads (Free Skill)" ([iMwydD_9l-M](https://www.youtube.com/watch?v=iMwydD_9l-M)). It pitches a free skill that turns past ad data into the next winning ads.
- "How to Create Meta Ads with Claude Code Using AI" ([mHOz59Etb-Y](https://www.youtube.com/watch?v=mHOz59Etb-Y)).
- "How I automated Meta ads with Claude lol" ([YsD7e-bv77k](https://www.youtube.com/watch?v=YsD7e-bv77k)). Per its snippet, Claude generates 20 static Meta ads, writes the copy, builds the campaign in Ads Manager and schedules it to run every Monday.
- "How I Use Claude to Automate Meta Ads Reporting" ([mAD1zIs18wY](https://www.youtube.com/watch?v=mAD1zIs18wY)).
- "How to Connect Claude to Meta Ads (Official MCP Server)" ([JcwAT_OTIl8](https://www.youtube.com/watch?v=JcwAT_OTIl8)).
- "Meta MCP + Claude = €1100+ Ads" ([3HZ7F82D8PI](https://www.youtube.com/watch?v=3HZ7F82D8PI)).
- Charlie Automates, "Automate Your Facebook Ads With Claude Code (Meta Ads MCP)". It uses two MCP servers, Meta's official one and Higgsfield, plus ffmpeg for auditing video ads ([charlieautomates.com free resources](https://charlieautomates.com/free-resources/)).

### Inferences
- **Timing.** The heaviest wave of "Claude Code + Meta Ads" YouTube content (Apr–May 2026) came right after Meta's official Ads MCP/CLI release on 2026-04-29 ([learnaiwithmariah.com](https://learnaiwithmariah.com/guides/meta-ads-mcp/); [get-ryze.ai](https://www.get-ryze.ai/blog/meta-ads-official-mcp-cli-launch)). That wave is just before the window. In-window videos lean toward complete courses (V1), tool demos (V2), creative production (V3) and "safe connection" or "end-to-end campaign" walkthroughs (V4, V5).
- **Language.** Spanish and Portuguese creators are over-represented in this niche, both in and before the window.
- **Strength of verification.** The five counted videos meet the date bar at different strengths. Only V1 and V2 have explicit calendar dates. V3–V5 depend on relative-age metadata.

### Gaps
- No transcripts, view counts, lengths (except V1 and V2) or on-screen content could be checked, because youtube.com and transcript sites were unreachable.
- V2's YouTube URL and the channels behind V4 and V5 were not found. V4 and V5 could even be the same channel, which cannot be ruled out without page access.
- Hebrew searches ("קלוד קוד פייסבוק מודעות" etc.) returned no relevant videos.
- Dates for about 11 other relevant videos (listed above) could not be resolved. Some may fall inside the window.

## Q2. Which workflows recur across creators? (cross-video matrix)

### Takeaway
With only five counted videos, mostly seen through titles and descriptions, four practices appear in two or more in-window videos by different creators:
1. End-to-end campaign build by Claude.
2. Higgsfield-generated creative feeding Meta ads.
3. Read-only or safe-mode connection.
4. Audit/review of results by an agent.

The other practices are single-source within the window. They include the slash-command audit, the "judge" agent, modular ads and Cockpit dashboards. A few gain support only from out-of-window or undated videos.

### Cited Findings

#### Practice matrix (✔ = stated in title, description or companion page; nothing here was verified from video footage)

| Practice / claim | V1 Cordero (10-18) | V2 Agrici "Claude Ads Explained" (10-16) | V3 Hewitt (~09-05) | V4 "Connect Safely" (~11-11) | V5 "plans, builds, runs" (~11-04) | In-window count | Out-of-window or undated support |
|---|---|---|---|---|---|---|---|
| Claude plans, builds and launches a full Meta campaign | ✔ (campaigns module) | – | ? | – | ✔ | **2** | AdStack (p1VI1dlZrk0, May); Meta CLI video (KsO9EnKFz1k, May); YsD7e-bv77k (undated) |
| AI creative generation via Higgsfield feeding Meta ads | ✔ (Higgsfield graphics, 1:53:56) | – | ✔ (AI video ads) | – | ? | **2** | Charlie Automates (undated; Higgsfield MCP) |
| Read-only or "safe" connection first | – (not stated) | ✔ (read-only by default) | – | ✔ (reads spend/results, can't change ads) | – | **2** | "Método SEGURO" (368JQmfakVg, May); "sin bloqueos" (X_ryYzBVAvo, undated) |
| Account audit / performance review by an agent | ✔ ("juez que revisa resultados") | ✔ (/ads meta audit, pass/fail checks) | – | ✔ (reads spend and results; analysis implied) | – | **2–3** | "Dejé de auditar Meta Ads manualmente" (43hYND_jgLc, Apr) |
| Creative-fatigue detection | – | ✔ (Tier-1 Meta diagnostic per repo) | – | – | – | **1 (single-source)** | – |
| Slash-command / plugin-skill packaging (`/ads meta`) | – | ✔ | – | – | – | **1 (single-source)** | AdStack skill (May); "Free Skill" video (iMwydD_9l-M, undated) |
| Business-context "Marketing Machine" (context → production → review loop) | ✔ | – | – | – | – | **1 (single-source)** | – |
| "Modular ads" (component-based ad assembly) | ✔ | – | – | – | – | **1 (single-source)** | – |
| Dashboard / Cockpit UI over audit output | – | ✔ (precomputed demo) | – | – | – | **1 (single-source)** | – |
| Scheduled recurring runs (e.g., weekly) | – | – | – | – | – | **0** | YsD7e-bv77k ("every Monday", undated) |
| Competitor Ad Library analysis | – | – | – | – | – | **0** | none found in videos |
| Budget reallocation rules | – | – | – | – | – | **0** | none found in videos |
| Naming conventions | – | – | – | – | – | **0** | none found in videos |

Sources for each cell: V1 [YouTube](https://www.youtube.com/watch?v=rVnDx6aTovg) and [bencorde.com](https://bencorde.com/blog/curso-meta-ads-claude-code/). V2 [claude-ads.md](https://claude-ads.md/blog/how-to-use-claude-ads) and [GitHub](https://github.com/AgriciDaniel/claude-ads). V3 [YouTube](https://www.youtube.com/watch?v=xSnLeB_m-GQ). V4 [YouTube](https://www.youtube.com/watch?v=puz8lAWbVwg). V5 [YouTube](https://www.youtube.com/watch?v=gkRSUXD-HuM). Out-of-window and undated sources are as listed under Q1.

- **Tool stacks named in video metadata:**
  - Meta's official Ads MCP or CLI appears in the May video KsO9EnKFz1k.
  - Higgsfield appears in V1, V3 and Charlie Automates.
  - The `claude-ads` plugin appears in V2.
  - None of the in-window video snippets names Pipeboard, so that tool is absent from in-window video evidence.
  - Non-video guides widely cite Pipeboard and Meta's `claude mcp add --transport http meta-ads https://mcp.facebook.com/ads` ([pipeboard.co](https://pipeboard.co/guides/meta-ads-mcp); [admanage.ai](https://admanage.ai/blog/connect-meta-ads-mcp-to-claude)). That ecosystem belongs to the tooling researcher.

### Inferences
- **The strongest cross-creator pattern** is pairing Claude Code (the planner and operator) with a separate generative-media tool, usually Higgsfield, so that creative production and campaign operations sit in one terminal loop. V1, V3 and Charlie Automates (date unknown) all show it.
- **Many "agency" tasks are absent.** Naming conventions, competitor Ad Library mining, rule-based budget reallocation and daily scheduled audits are common in written guides but did not show up in any in-window video metadata. This may reflect what titles and descriptions omit rather than what the videos lack.

### Gaps
- Without transcripts, I could not compare specific prompts, CLAUDE.md contents, subagent designs or the KPIs each creator used.
- V1 is over 3 hours long and very likely covers much more, including KPIs, budget and possibly Andromeda. The chapters list was only partly visible.

## Q3. Which guardrails do the creators recommend?

### Takeaway
"Safe / read-only first" is the single most visible guardrail theme in video titles and descriptions. It appears in V4 and V2 in the window and in two Spanish videos outside it or undated. Account-ban fear drives this framing. The paused-by-default and approval-before-activation pattern is widely documented in tools and written guides, but I could not confirm it was shown in any in-window video.

### Cited Findings
- **V4** is entirely framed around a "safe" connection in which Claude Code reads spend, results and campaigns but cannot change ads ([YouTube](https://www.youtube.com/watch?v=puz8lAWbVwg)).
- **V2's plugin** is read-only by default, does not change accounts on its own, and calls itself "capability-gated" for account changes ([GitHub](https://github.com/AgriciDaniel/claude-ads); [adadvisor.ai](https://adadvisor.ai/blog/what-is-claude-ads)). Its docs say it works on exports or pasted data rather than credentials ([claude-ads.md docs](https://claude-ads.md/docs)).
- **Ban risk (out of window).** In the May 22 Meta-CLI video, a viewer raised reports of ad accounts being banned after connecting Claude Code ([YouTube](https://www.youtube.com/watch?v=KsO9EnKFz1k)). Spanish creators titled videos "Método SEGURO" ([368JQmfakVg](https://www.youtube.com/watch?v=368JQmfakVg)) and "Método OFICIAL… sin bloqueos" ([X_ryYzBVAvo](https://www.youtube.com/watch?v=X_ryYzBVAvo)).
- **What the ban fear is about, per one agency (not a video).** Meta does not ban accounts for "using AI". It throttles or flags accounts whose code behaves badly against the Marketing API ([zentric.digital](https://www.zentric.digital/insights/claude-code-meta-ads-api-ban-risk)).
- **Patterns documented in non-video sources, which video creators likely mirror (unconfirmed for videos):**
  - Campaigns are created PAUSED and activated only on confirmation, with rules written in CLAUDE.md ([serprise.agency](https://serprise.agency/en/blog/claude-code-meta-ads/); [treg.to](https://treg.to/ai-ads)).
  - Grant only `ads_read` or `ads_mcp_management` to start ([wittelsbach.ai](https://www.wittelsbach.ai/blog/connect-claude-chatgpt-to-meta-ads-read-only/)).
  - Set an account spending limit and keep write tools on approval ([grayn.ai](https://grayn.ai/blog/meta-ads-mcp)).
  - Never change budgets by more than ~20% at once, to avoid resetting the learning phase ([adsuploader.com](https://adsuploader.com/blog/meta-ads-agent-skills)).
  - The open-source `claude-media-buyer` repo, also non-video, builds campaigns paused and turns them on only when the user says so ([GitHub](https://github.com/PlasmaLemur88/claude-media-buyer)).

### Inferences
- In-window video creators seem to have adopted "read-only / safe" as a selling point, largely in response to ban anxiety that surfaced in spring 2026.
- The more detailed guardrails probably appear inside longer videos such as V1, but I can't confirm that. They include paused-by-default, spend caps, approval gates and the 20% budget-step rule.

### Gaps
- I could not see whether V1, V3 or V5 show approval gates, spend caps or paused-by-default campaigns on screen. V5's "runs all my meta ads" framing suggests more autonomy, but its guardrails are unknown.

## Q4. What results and metrics do the creators claim, and how credible are they?

### Takeaway
None of the in-window video metadata I could access contains a quantified performance claim (CPA, ROAS, CTR or time saved). The only hard numbers in video metadata are out of window and are credentials or income hooks rather than measured results: "$200M managed spend" (AdStack), "€1100+" (undated) and "Make You RICH" (V7, borderline). The numeric claims in this space come mostly from blogs and newsletters, not videos.

### Cited Findings
- **Credential claim, out of window:** the creator says they managed "$200M in Meta ad spend through my agency" and packaged that into the AdStack skill ([YouTube p1VI1dlZrk0](https://www.youtube.com/watch?v=p1VI1dlZrk0)). It is unverifiable and is a credential, not a result from Claude Code.
- **Income or hook titles:** "Meta MCP + Claude = €1100+ Ads" (date unverified) ([YouTube](https://www.youtube.com/watch?v=3HZ7F82D8PI)) and "Claude + Meta Ads Will Make You RICH in 2026!" (approx. 2026-06-18) ([YouTube](https://www.youtube.com/watch?v=SPxfzRmzMv0)). No methodology was visible.
- **Time and speed claims:**
  - "Full Meta campaign in 20 Minutes" (out of window) ([YouTube](https://www.youtube.com/watch?v=p1VI1dlZrk0)).
  - "20 static Meta ads… schedule… every Monday" (undated) ([YouTube](https://www.youtube.com/watch?v=YsD7e-bv77k)).
  - These are speed-of-build claims, not performance outcomes.
- **Numbers from non-video sources, for contrast:**
  - "$2K into $15K in 7 days" ([digicurator blog](https://blog.digicuratoragency.com/run-meta-ads-with-claude-code/)).
  - "2 campaigns delivering 80% of conversions at 40% below target CPA" ([stormy.ai](https://stormy.ai/blog/claude-code-meta-ads-automation-playbook)).
  - "22%/23% higher ROAS", unattributed ([stormy.ai](https://stormy.ai/blog/maximizing-creative-velocity-claude-code-meta-ads)).
  - A ~200 ads running through a Claude Code + Gemini + Graph API pipeline ([jamesdevonport.com](https://jamesdevonport.com/p/how-i-built-an-automated-ad-machine)).
  - All of these are self-reported and none gives a method or a control.

### Inferences
- **Credibility is low.** The headline numbers in this niche are income, speed or credential hooks, not controlled before/after performance data. I found no in-window video with verifiable CPA, ROAS or CTR deltas.

### Gaps
- Transcripts would be needed to check whether V1 or V5 cite in-video results such as account screenshots or ROAS figures.

## Q5. What do the videos say about Meta's delivery algorithm (Andromeda, Advantage+, broad targeting, creative-as-targeting) and how it should shape what Claude Code automates?

### Takeaway
None of the in-window video titles, descriptions or companion pages I could access mention Andromeda, Advantage+ or broad targeting explicitly. The algorithm-aware framing is implicit at most. It shows in the emphasis on producing many distinct creatives (V1's modular ads and Higgsfield graphics, V3's AI video ads) rather than on targeting automation. Explicit algorithm reasoning appears in written guides, not in the video evidence I could reach.

### Cited Findings
- **V1:**
  - Focuses on creative production ("anuncios modulares", Higgsfield graphics) plus a results-review "judge" ([bencorde.com](https://bencorde.com/blog/curso-meta-ads-claude-code/)).
  - A separate Spanish course by Sanskar Tiwari, a different creator and paid, not confirmed as a YouTube video in the window, has a chapter titled "Optimiza para ventas, no para tráfico" (optimise for sales, not traffic) ([sanskartiwari.io](https://www.sanskartiwari.io/library/curso-meta-ads-con-claude/optimiza-para-ventas-no-para-trafico)).
- **V3** centres on generating AI video ads at volume, i.e., the creative supply side ([YouTube](https://www.youtube.com/watch?v=xSnLeB_m-GQ)).
- **Non-video guides, which the algorithm researcher covers:**
  - Claude Code decides which ads to create while Advantage+ handles delivery ([deepsolv.ai, via search summary](https://deepsolv.ai/blog/how-to-create-meta-ads-using-claude-code-in-2026-the-complete-automation-guide)).
  - Andromeda groups visually similar ads, so diversity of concepts matters more than volume of cosmetic variants ([adtest.ai](https://adtest.ai/meta-andromeda/); [michaelpatrickcortez.com](https://michaelpatrickcortez.com/blog/meta-ads-claude-code/)).

### Inferences
- **What creators automate.** The in-window creators' focus on creative generation (Higgsfield) and on review/audit, rather than on audience-building, fits a post-Andromeda logic in which creative is the main lever and targeting is broad. This is my inference; no video metadata states it.

### Gaps
- No direct video statement about Andromeda, Advantage+ or creative-as-targeting could be verified. Answering this needs transcripts, especially of V1 (3h+) and V5.
