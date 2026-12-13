# Meta's Ad Delivery Engine in 2026: what the evidence supports for lowering CPA and raising conversion rates

Research note (as of 2026-12-13). **Network limit:** page fetches were blocked in this session for engineering.fb.com, facebook.com (Business Help Center), jonloomer.com, ppc.land and finance.yahoo.com. All evidence below therefore comes from web-search result summaries and snippets of the cited pages, not from reading the full pages. Numbers attributed to Meta pages were seen in search snippets or in trade-press reporting of those pages. Exact wording and figures should be spot-checked against the originals before publication.

**Grading key used on every finding:**
- **[OFFICIAL]**: Meta's own documentation, engineering blog, newsroom or earnings call.
- **[CONSENSUS 3+]**: three or more independent practitioner, agency or data sources.
- **[PARTIAL 2]**: two independent sources.
- **[SINGLE]**: one source.
- **[CONTESTED]**: sources disagree.
- **[UNVERIFIED]**: the figure circulates widely but has no traceable primary source.

Every source is dated. Material from before 2025 is flagged as possibly outdated.

---

## 1. Meta's delivery stack (Andromeda, GEM, Lattice, Advantage+) and what Meta says about creative diversity / "creative as targeting"

### Takeaway
Meta's delivery stack works in stages:
1. **Retrieval (Andromeda):** narrows tens of millions of candidate ads to a few thousand per person.
2. **Ranking:** GEM is the central foundation model. It "teaches" Lattice-style unified models and the per-surface vertical models.
3. **Auction:** total value = bid, estimated action rate and ad quality.

Because retrieval matches ads to people using the ad's own content and signals, distinct creative concepts reach distinct pockets of users. This is the mechanism behind "creative is the new targeting." Meta officially describes creative diversification as the main lever for finding relevant audiences. The specific counts and "similarity thresholds" that circulate are not Meta-published.

### Cited Findings

**Andromeda (retrieval)**
- **[OFFICIAL, Dec 2, 2024]** Meta's engineering post introduced Andromeda as its "next-gen personalized ads retrieval engine" powering Advantage+ automation. Retrieval is the stage that narrows the candidate ad pool to a few thousand per user before ranking. — [Engineering at Meta, 2024-12-02](https://engineering.fb.com/2024/12/02/production-engineering/meta-andromeda-advantage-automation-next-gen-personalized-ads-retrieval-engine/); trade coverage: [MediaPost, Dec 2024](https://www.mediapost.com/publications/article/401591)
  - Note 1: one analysis points out that this post is about model capacity, indexing and hardware (NVIDIA Grace Hopper, MTIA). The creative-diversity argument comes from Meta's separate advertiser guidance, not from the engineering post. — [AdManage.ai, 2026](https://admanage.ai/blog/meta-andromeda); [Madgicx](https://madgicx.com/blog/meta-andromeda)
  - Note 2: the widely quoted launch figures (+6% retrieval recall, +8% ad quality on selected segments, a ~10,000x increase in model complexity) come from my prior knowledge of that post. They could not be re-verified this session.
- **[OFFICIAL, Oct 28, 2026]** Meta's follow-up post, "Meta Andromeda: Powering the Next Generation of Ads Retrieval Through Model-System Co-Design," describes:
  - a single fused GPU kernel per user–ad interaction, with intermediate results kept in GPU registers and shared memory;
  - co-location of per-user request logic;
  - an NVIDIA collaboration.

  Meta claims Andromeda has delivered a **2.4% increase in conversions on Facebook since 2025**. Earlier stated next steps were an autoregressive loss function and MTIA deployment. — [Engineering at Meta, 2026-10-28](https://engineering.fb.com/2026/10/28/ml-applications/meta-andromeda-next-gen-ads-retrieval-gpu-co-design/); reported by [PPC Land, Oct/Nov 2026](https://ppc.land/meta-says-andromeda-lifted-facebook-conversions-2-4-since-2025/)
- **[OFFICIAL, May 26, 2026]** Meta published "SilverTorch: index as model," a new retrieval paradigm for recommendation systems. It signals continued retrieval-architecture change in 2026; details were not retrievable. — [Engineering at Meta, 2026-05-26](https://engineering.fb.com/2026/05/26/ml-applications/silvertorch-index-as-model-new-retrieval-paradigm-recommendation-systems/)
- **[CONTESTED]** "Andromeda 2.0" is an industry nickname, not an official Meta product name. — [AdManage.ai, 2026](https://admanage.ai/blog/meta-andromeda)

**GEM (ranking foundation model)**
- **[OFFICIAL, Nov 10, 2025]** Meta describes GEM (Generative Ads Recommendation Model) as:
  - the "central brain" and the largest RecSys foundation model in the industry, trained at LLM scale;
  - built on an enhanced Wukong architecture (stackable factorization machines with cross-layer attention);
  - transferring knowledge by distillation: GEM → domain foundation models → hundreds of user-facing vertical models.

  Reported results: **+5% ad conversions on Instagram and +3% on Facebook Feed in Q2 2025.** — [Engineering at Meta, 2025-11-10](https://engineering.fb.com/2025/11/10/ml-applications/metas-generative-ads-model-gem-the-central-brain-accelerating-ads-recommendation-ai-innovation/); [InfoQ, Dec 2025](https://infoq.com/news/2025/12/meta-gem-ads-model)
- **[OFFICIAL, Oct 13, 2026]** The 2026 GEM generation:
  - moves from per-domain optimizations to a single central foundation model;
  - reports an "LLM-like scaling law" at 2.5x the model complexity of earlier versions;
  - uses a new architecture, **Kunlun**, which gives a 2x performance gain at equal compute vs. the previous Interformer.

  — [Engineering at Meta, 2026-10-13](https://engineering.fb.com/2026/10/13/ml-applications/metas-generative-ads-model-gem-scaling-the-central-model-and-compute-engine-for-frontier-ads-ai)
- **[OFFICIAL via trade press, 2026]** PPC Land reports Meta saying GEM lifted conversions **18.9% across its apps** (headline only; period and method not seen). — [PPC Land, 2026](https://ppc.land/meta-says-its-gem-ads-model-lifted-conversions-18-9-across-its-apps/)
- **[OFFICIAL, Aug 5, 2026]** Meta engineering post on a multi-stage ads-ranking architecture, "From user sequences to scaling laws." Search snippets also cite an Adaptive Ranking Model on Instagram with **+3% ad conversions and +5% CTR** for targeted users. — [Engineering at Meta, 2026-08-05](https://engineering.fb.com/2026/08/05/ml-applications/from-user-sequences-to-scaling-laws-a-multi-stage-architecture-for-metas-ads-ranking/)

**Lattice**
- **[OFFICIAL, May 11, 2023 — possibly outdated]** Lattice is a "holistic model architecture." It learns to predict ad performance across many datasets and optimization goals that were previously served by numerous smaller, siloed models. — [Meta AI blog, 2023-05-11](https://ai.meta.com/blog/ai-ads-performance-efficiency-meta-lattice/); [SiliconANGLE, 2023-05-11](https://siliconangle.com/2023/05/11/meta-details-generative-ai-ad-tools-large-scale-lattice-model-architecture/)
- **[OFFICIAL research, Dec 2025]** The Lattice arXiv paper ("Model Space Redesign for Cost-Effective Industry-Scale Ads Recommendations") reports:
  - **+10% on revenue-driving top-line metrics**;
  - **+11.5% user satisfaction**;
  - gains from cross-domain knowledge sharing, data consolidation, model unification and distillation.

  — [arXiv 2512.09200, Dec 2025](https://arxiv.org/abs/2512.09200)

**Earnings calls (2026)**
- **[OFFICIAL, Q3 2026 call, Oct 2026]** Stated results:
  - Generative retrieval launched on Facebook Feed: **~2% conversion lift** in targeted segments.
  - GEM expanded to more surfaces: **+1.7% off-site conversions, +9.6% app-ad conversions**. One transcript renders the model name as "JEM," others as GEM.
  - Andromeda scaling: **+1.4% conversions** on Facebook.
  - **~10 million advertisers** used at least one generative-AI creative tool in the quarter.
  - Family of Apps ad revenue $63.1B (+26%); **impressions +10%, average price per ad +14% YoY.**

  — [Motley Fool transcript, 2026-10-21](https://www.fool.com/earnings/call-transcripts/2026/10/21/meta-meta-q3-2026-earnings-call-transcript/); [StockAnalysis transcript](https://stockanalysis.com/stocks/meta/transcripts/718643-q3-2026/); [Benzinga transcript](https://www.benzinga.com/news/26/10/62514401/meta-platforms-q3-2026-earnings-call-transcript); [ROIC transcript](https://www.roic.ai/quote/META/transcripts/2026-year/3-quarter); [Meta transcript PDF via Medianama](https://www.medianama.com/wp-content/uploads/2026/10/META-Q3-2026-Earnings-Call-Transcript.pdf)
- **[OFFICIAL, Q2 2026 call, Jul 29, 2026 — figures seen only in search summaries]**
  - Ranking and user-understanding improvements: +8.3% ad clicks and a 15.7% conversion uplift on Facebook.
  - Advantage+ end-to-end solutions at a **>$75B annual revenue run rate**.
  - One SMB case: +13% incremental purchases after moving to Advantage+ sales campaigns.

  — [Meta Q2 2026 transcript PDF via Medianama](https://www.medianama.com/wp-content/uploads/2026/07/META-Q2-2026-Earnings-Call-Transcript.pdf); [ROIC Q2 2026](https://www.roic.ai/quote/META/transcripts/2026-year/2-quarter)

**Advantage+**
- **[OFFICIAL, 2025]** "Advantage+ sales campaigns" and "Advantage+ app campaigns" are the updated, streamlined versions of Advantage+ shopping campaigns (ASC) and Advantage+ app campaigns. They are now created through a unified Advantage+ campaign flow. — [Meta Marketing API docs: Advantage+ Campaign Experience](https://developers.facebook.com/docs/marketing-api/advantage-campaigns)
- **[SINGLE, 2026 guide]** A campaign shows as "Advantage+ on" when three settings are on: Advantage+ campaign budget, Advantage+ audience in at least one ad set, and all placements. Advantage+ is on by default for lead campaigns. — [AdsUploader / Marketlube summaries, 2026](https://marketlube.in/blog/meta-ads-updates)

**What Meta says about creative diversity**
- **[OFFICIAL via secondary, Apr 2025]** Meta's "The Creative Advantage" guidance calls creative diversification "the best lever to find the most relevant audiences." It defines diversification as ads with different themes, messages and visuals. — [eCommerce Fastlane summary](https://ecommercefastlane.com/whats-working-on-meta-ads-dtc-brands/); [Madgicx](https://madgicx.com/blog/meta-andromeda)
- **[OFFICIAL via interview]** Meta's Head of e-Commerce described diversification as "a variety of ad formats and concepts in your campaign to reach new audiences, combat fatigue, and inspire action." — [AdNews AU](https://adnews.com.au/news/creative-is-the-new-targeting-5-tips-to-maximise-ad-performance)

**"Creative as targeting": practitioner consensus**
- **[CONSENSUS 3+, 2025–2026]** Andromeda is retrieval, not targeting. Distinct concepts let the system find distinct audiences, so creative now does the work interests used to do.
  - **Jon Loomer** (Sept 3, 2025; Dec 3, 2025) calls it "the ad retrieval engine." He stresses that diversification ≠ making 50 ads and that cosmetic variants add little.
  - **Common Thread Collective (CTC)** (2026) says targeting selections matter far less than the creative you put into the system. It calls Andromeda "creative-first retrieval" and GEM the ranking layer.
  - **Motion** connects Andromeda to Black Friday/Cyber Monday (BFCM) performance.
  - **Battlebridge** argues "ten similar ads count as one."

  — [Jon Loomer Pubcast, 2025-09-03](https://pubcast.jonloomer.com/creative-diversification-is-the-new-targeting/); [Jon Loomer Pubcast, 2025-12-03](https://pubcast.jonloomer.com/stop-blaming-andromeda-for-your-results/); [Jon Loomer, Andromeda & creative diversification](https://www.jonloomer.com/meta-andromeda-creative-diversification/); [CTC, "How Meta Actually Works in 2026"](https://commonthreadco.com/blogs/coachs-corner/how-meta-actually-works-2026); [Motion, Andromeda impact on BFCM](https://motionapp.com/blog/andromeda-impact-on-bfcm); [Battlebridge](https://battlebridge.com/blog/meta-andromeda-and-creative-diversity-why-ten-similar-ads-count-as-one/)
- **[PARTIAL 2 / not in Meta public docs]** Practitioners say Andromeda clusters near-duplicate ads under one "Entity ID," so near-identical variants compete as one retrieval candidate. — [AdsUploader, 2026](https://adsuploader.com/blog/meta-andromeda); [Battlebridge](https://battlebridge.com/blog/meta-andromeda-and-creative-diversity-why-ten-similar-ads-count-as-one/)
- **[UNVERIFIED]** A "Creative Similarity Score above 60% triggers retrieval suppression" appears in several blogs. They attribute it to "performance data," not to Meta. Treat it as folklore. — [search summary of Andromeda guides, incl. Madgicx](https://madgicx.com/blog/meta-andromeda)

### Inferences
- Gains from Meta's 2025–2026 model upgrades are each small (roughly 1–5% per launch) but compound. The main advertiser lever is supplying inputs that the retrieval and ranking models can match to different people:
  - distinct creative concepts;
  - clean, high-volume conversion signal;
  - enough budget per learning unit.
- Rising average price per ad (+14% YoY in Q3 2026) means efficiency gains have to come from conversion rate and signal quality, not cheaper inventory.

### Gaps
- The full text of the Oct 2026 Andromeda post, the Oct 2026 GEM post and the 18.9% GEM figure could not be read (domains blocked). Their methodology, time windows and which advertisers benefited are unknown.
- I found no official Meta statement giving a specific number of "diverse" creatives that maximizes retrieval reach, or any official similarity threshold.

---

## 2. Account structure: consolidation, CBO/Advantage+ campaign budget, ads per ad set, learning phase, edits, budget changes, ABO vs CBO

### Takeaway
The strongest 2026 evidence is official. In Oct 2026 Meta said ad sets with fewer than ~50 conversions/week cost **~28% more per purchase**, and it published a formula for how many ad sets a budget can support. That makes consolidation an official, quantified recommendation rather than practitioner lore.

Other points:
- The learning phase (~50 optimization events in 7 days after a significant edit) is long-standing Meta guidance.
- The "20% budget-change rule" is a practitioner heuristic, not a Meta-published threshold.
- Meta's native creative-testing tool (2025) is now the cleanest way to test ads without disturbing a scaling campaign.

### Cited Findings

**Consolidation**
- **[OFFICIAL, Oct 21, 2026]** Meta published analysis that ad sets with fewer than ~50 weekly conversions ran **~28% more expensive per purchase**.
  - Formula: max ad sets ≈ **total weekly budget ÷ (cost per result × 50)**.
  - Example: $20,000/week at a $40 cost per purchase supports ~10 ad sets; at $100 it supports ~4.
  - Meta did not publish sample size or method.

  — [PPC Land, 2026-10-25](https://ppc.land/meta-says-ad-sets-under-50-weekly-conversions-cost-28-more-per-purchase/); [Palai Media](https://palai.media/en/news/meta-ad-sets-under-50-conversions-cost-more)
  - **[SINGLE dissent]** A B2B-focused commentary argues the effect may be confounded. Low-volume ad sets usually have small budgets, so budget rather than ad-set count may drive the cost. — [Mobilocard, 2026](https://www.mobilocard.com/news/the-fifty-conversion-threshold-b2b-cannot-clear)
- **[CONSENSUS 3+, 2026]** Agencies converge on fewer ad sets, broad audiences, more distinct creatives per ad set and budget at campaign level. Their supporting CPA claims are anecdotal, for example one agency reporting ~25% lower CPA after merging five interest ad sets into one and raising creatives from 5 to 12.
  - One guide: if more than 40% of ad sets are in learning, consolidation will matter more than any creative change.
  - Below ~$10–20K/month spend, consolidate hard.

  — [Capconvert, 2026](https://www.capconvert.com/learn/blog/meta-ads-account-structure-2026); [Skaleit Agency, 2026](https://skaleit.agency/blog/facebook-ad-structures-post-andromeda-scaling/); [Top Growth Marketing](https://topgrowthmarketing.com/meta-andromeda-update/); [Value Creation (note.com), 2026](https://note.com/vc_note/n/n2d11abb8d415?hl=en); [AdLibrary, 2026](https://adlibrary.com/posts/meta-campaign-structure)
- **[UNVERIFIED]** The "ad sets with diversified creative improved CPA ~32% and reach ~9% per Meta verification data" claim was seen in an agency summary. No primary Meta source was found. — [search summary, Value Creation note.com](https://note.com/vc_note/n/n2d11abb8d415?hl=en)

**Learning phase and edits**
- **[OFFICIAL (long-standing) + CONSENSUS 3+]** The learning phase ends after ~50 optimization events within 7 days of the last significant edit. Significant edits that reset learning include:
  - targeting changes;
  - creative changes (adding or editing ads);
  - changes to the optimization event;
  - large budget or bid changes;
  - pausing for 7+ days.

  "Learning Limited" flags ad sets unlikely to reach 50. — [Meta Business Help Center: About the learning phase](https://www.facebook.com/business/help/112167992830700) (could not be fetched this session); [Jetfuel, 2026](https://jetfuel.agency/what-is-the-meta-ads-learning-phase-how-to-exit-it-faster-in-2026/); [Blip, 2026](https://withblip.com/blog/meta-ads-learning-phase-bulk-editing/); [Refinex Media](https://refinexmedia.com/article-google-ads-learning-phase)
- **[CONTESTED] The 20% budget rule.** Most guides say budget changes over ~20% reset learning and recommend spacing changes 3–4 days apart. However, Meta publishes no percentage. Its help text contrasts a $100→$101 change (not significant) with a $100→$1,000 change (significant). — [Copilotverse](https://www.copilotverse.io/blog/does-changing-your-budget-reset-meta-learning-phase); [Refinex Media](https://refinexmedia.com/article-google-ads-learning-phase); contra (20% as rule) [Jetfuel, 2026](https://jetfuel.agency/what-is-the-meta-ads-learning-phase-how-to-exit-it-faster-in-2026/)

**Testing vs. scaling (ABO vs CBO)**
- **[OFFICIAL feature + PARTIAL 2 practitioner]** Meta rolled out a native **Creative Testing** feature in Ads Manager in 2025. It is set up from the ad level ("Creative test → Set up test") and:
  - tests 2–5 variants (some accounts now 10);
  - uses a designated share of campaign budget (typically up to ~20%);
  - creates the variants as duplicates (existing ads can't be tested);
  - does not reset learning on the active ads;
  - reportedly requires the Highest Volume bid strategy (single-source).

  — [Jon Loomer, creative testing tool](https://www.jonloomer.com/meta-creative-testing/); [Jon Loomer, expanding to 10 ads](https://www.jonloomer.com/qvt/meta-expanding-creative-testing-10-ads/); [Jon Loomer, problems](https://www.jonloomer.com/qvt/creative-testing-feature-problems/); [Jon Loomer Pubcast, 2026-01-06](https://pubcast.jonloomer.com/make-creative-testing-part-of-your-process/); [First Pier guide](https://www.firstpier.com/resources/meta-ads-creative-testing)
- **[PARTIAL 2]** A common practitioner pattern is ABO (or the native test tool) for isolated tests and CBO/Advantage+ campaign budget for scaling. RevenueCat's frameworks for subscription apps warn: "Don't wait for statistical significance, it's going to limit how fast you can move." — [RevenueCat, 7 Meta ad testing frameworks for subscription apps](https://www.revenuecat.com/blog/growth/7-meta-ad-testing-frameworks-for-subscription-apps); [Channable](https://www.channable.com/blog/meta-creative-testing)

**Ads per ad set**
- **[CONTESTED]** Recommended ads per ad set or campaign:
  - Shuttlerock says Meta recommends a minimum of 10 unique creative assets, with 20–30 optimal.
  - Another agency suggests 10–20 ads vs. the older "six."
  - Meta allows up to 150 ads per ASC.
  - Some sources say Meta's only published count is "≥20 diversified ads per ASC plus 20–30% of budget for testing."
  - Others (and Jon Loomer) say there is no official magic number and that more near-duplicates don't help.

  — [Shuttlerock](https://blog.shuttlerock.com/enhance-advantage-shopping-campaigns-with-creative-diversification); [Jon Loomer](https://www.jonloomer.com/meta-andromeda-creative-diversification/); [AdManage.ai](https://admanage.ai/blog/meta-andromeda)

### Inferences
- In 2026 the safest structure for most advertisers is:
  - one prospecting/sales campaign with Advantage+ campaign budget;
  - one or very few broad ad sets, sized so each can clear ~50 events/week using Meta's own formula;
  - many conceptually distinct ads;
  - new concepts introduced through the native testing tool or a small separate test campaign, rather than editing live ad sets.
- Budget changes on a stable ad set should be infrequent and moderate. There is no official "safe %", so treat 15–20% steps as a cautious convention.

### Gaps
- The "Advantage+ campaign budget lowers CPA by an average of 4.6%" figure appeared in an agency search snippet. I could not trace it to a Meta document or a specific page.
- I found no independent large-sample study isolating consolidation's effect on CPA. Meta's 28% figure has no published methodology.

---

## 3. Targeting in 2026: broad vs. interests vs. lookalikes vs. Advantage+ audience; when exclusions/custom audiences matter

### Takeaway
Targeting inputs are now mostly *suggestions* to Advantage+ audience. The hard constraints Meta always obeys are:
- location;
- minimum age;
- language;
- custom-audience exclusions.

Detailed-targeting (interest) exclusions were removed in 2025. Practitioner consensus is that broad/Advantage+ audience plus diverse creative beats stacked interests for most conversion campaigns. Custom audiences and exclusions still matter for retention vs. acquisition separation and for capping spend on existing customers. Evidence on lookalikes in 2026 is thin.

### Cited Findings
- **[CONSENSUS 3+, 2026]**
  - Meta removed detailed-targeting exclusions from ad sets; one guide dates this to **Mar 31, 2025**, with existing exclusions stripped from campaigns.
  - **Custom-audience exclusions still work as hard constraints**, including inside Advantage+ audience, alongside location, minimum age and language.

  — [Conversios, 2026 guide](https://www.conversios.io/blog/meta-advantage-audience-vs-detailed-targeting-2026-guide/); [AdsUploader, custom audience exclusions 2026](https://adsuploader.com/blog/facebook-custom-audience-exclusions); [SureSocial, 2026-10-10](https://suresocial.agency/2026/10/10/advantage-plus-campaigns/); [Stefan Riemeyer guide](https://stefanriemeyer.com/guides/advantage-plus-sales-campaigns/)
- **[SINGLE, 2026; attribution inferred from snippet]** In Advantage+ sales campaigns, the legacy ASC "existing-customer budget cap" was removed. The suggested replacement is two ad sets in one campaign: one including the customer list with a spend limit, and one excluding it. — [Stefan Riemeyer, "Advantage+ Sales replaces Shopping: what remains"](https://stefanriemeyer.com/guides/advantage-plus-sales-campaigns/)
- **[CONSENSUS 3+]** "Targeting selections matter far less than the creative you put into the system" (CTC 2026). Jon Loomer and multiple agencies say the same, recommending broad audiences and letting creative define who is reached. — [CTC, 2026](https://commonthreadco.com/blogs/coachs-corner/how-meta-actually-works-2026); [Jon Loomer Pubcast, 2025-09-03](https://pubcast.jonloomer.com/creative-diversification-is-the-new-targeting/); [Value Creation (note.com), 2026](https://note.com/vc_note/n/n2d11abb8d415?hl=en); [Skaleit Agency](https://skaleit.agency/blog/facebook-ad-structures-post-andromeda-scaling/)
- **[OFFICIAL, background]** Meta's help documentation describes ad delivery as machine-learning driven: the system predicts which people are likely to take the optimization action. — [Instagram Help: How Instagram ads use machine learning](https://help.instagram.com/119516847899397)
- **[CONTESTED]** One Japanese agency notes increasing cases where CPA improved by leaving everything to Advantage+ with almost no narrowing. Others warn there is "no single best structure," and that B2B/niche offers may still need constraints. — [Value Creation (note.com), 2026](https://note.com/vc_note/n/n2d11abb8d415?hl=en); [Mobilocard, 2026](https://www.mobilocard.com/news/the-fifty-conversion-threshold-b2b-cannot-clear)

### Inferences
- For a global digital product, the targeting decisions that still bite are:
  - country/region selection, which is a hard constraint;
  - language;
  - excluding existing customers or trial users via custom audiences when the goal is new acquisition.

  Interests are better replaced by creative that self-selects the audience (persona- or use-case-specific ads).
- Lookalikes still exist but function mainly as signals within Advantage+ audience. No 2026 data showing they beat broad was found.

### Gaps
- No 2025–2026 controlled study comparing lookalikes vs. broad vs. Advantage+ audience on CPA was found.
- A claim that Meta stopped delivering campaigns using removed/consolidated interest categories on Jan 15, 2026 appeared once and was not corroborated.
- The exact date by which legacy ASC creation was blocked via API (one snippet said May 19, 2026) is unverified.

---

## 4. Creative: what "diversity" means, testing frameworks, volume, fatigue, hook/hold rate, UGC vs polished, 9:16 Reels, sound-on, AI-generated creative

### Takeaway
"Diversity" means different concepts: angle, message, persona, format and visual world. It does not mean color, headline or background tweaks. This is supported by Meta's guidance plus a 3+ practitioner consensus. Volume matters only insofar as it produces distinct concepts.

Further points:
- **9:16 vertical with audio, inside safe zones,** is Meta's official Reels recommendation.
- **Hook-rate benchmarks** are vendor conventions, not Meta standards.
- **AI-generated creative** helps CTR and cost efficiency, but evidence on conversion is mixed and category-dependent.
- **UGC vs. polished** is contested; most data is vendor-produced.

### Cited Findings

**What diversity means and how much volume**
- **[OFFICIAL via secondary + CONSENSUS 3+]** Diversification = different themes, messages and visuals, plus formats, aspect ratios, video edits, copy and headlines. Near-identical variants get consolidated, so budget flows to one asset. — [eCommerce Fastlane (Meta "Creative Advantage", Apr 2025)](https://ecommercefastlane.com/whats-working-on-meta-ads-dtc-brands/); [AdNews AU (Meta Head of e-Commerce)](https://adnews.com.au/news/creative-is-the-new-targeting-5-tips-to-maximise-ad-performance); [Jon Loomer](https://www.jonloomer.com/meta-andromeda-creative-diversification/); [Battlebridge](https://battlebridge.com/blog/meta-andromeda-and-creative-diversity-why-ten-similar-ads-count-as-one/); [Aspire, persona-driven creative](https://www.aspire.io/blog/why-persona-driven-creative-is-the-future-of-paid-social)
- **[CONTESTED] Volume.**
  - CTC cites "a study of over 1 million Meta ad creatives": brands running 20+ new ads/month achieved 65% higher ROAS than those testing fewer than 10. The study's origin is unclear.
  - Taylor Sicard's heuristic is ~1 new ad per $3K of spend, with a 5–15% creative "hit rate."
  - Jon Loomer argues diversity ≠ volume and advises phased testing / "creative stacks" instead of 20–50 ads at once.

  — [CTC, 2026](https://commonthreadco.com/blogs/coachs-corner/meta-andromeda-roas-creative-strategy-2026); [Taylor Sicard, 2026](https://taylorsicard.com/blog/meta-ads-creative-benchmarks-2026); [Jon Loomer Pubcast, 2025-12-03](https://pubcast.jonloomer.com/stop-blaming-andromeda-for-your-results/)

**Fatigue**
- **[SINGLE, practitioner]** "Fatigue doesn't mean your creative is bad; it means your audience has seen it too often." New, distinct concepts are the remedy. — [Jon Loomer](https://www.jonloomer.com/meta-andromeda-creative-diversification/)

**Hook rate and hook tactics**
- **[SINGLE data study, vendor] Motion 2026 Creative Benchmarks.**
  - Dataset: ~578,750 creatives and ~$1.29B spend, Sep 2025–Jan 2026.
  - Ranks 25+ hook tactics by hit rate and spend-use ratio.
  - Top hit-rate tactics sit at ~6–11%: Newness ~11.4%, Sale Announcement ~11.4%, Price Anchor ~10.9%, offer-only ~9.3%, confession ~8.7%.
  - Giveaway, Price Anchor and Announcement rank highest on spend-use ratio.

  — [Motion, Creative Benchmarks 2026: top hook tactics](https://motionapp.com/library/research/creative-benchmarks-2026/top-hook-tactics); [Vistalis summary](https://www.vistalis.net/guides/hook-rate)
- **[CONTESTED] Hook-rate thresholds.** Hook rate is usually 3-second views ÷ impressions, and Meta publishes no official benchmark.
  - One independent study of 479 video ads found a **median of 20.9%** (IQR ~14–30%).
  - A "25–35% solid" band is attributed to Motion by one site, but another says Motion publishes no such tiers.

  — [Biddyco](https://www.biddyco.com/blog-posts/hook-rate-benchmarks-meta); [Sepia Lab](https://sepia-lab.com/en/blog/hook-rate-benchmarks); [Vistalis](https://www.vistalis.net/guides/hook-rate)

**Reels / 9:16 / sound**
- **[OFFICIAL] Reels ad requirements and recommendations.**
  - Full-screen 9:16 vertical, under 90 s.
  - No copyrighted music, GIFs, interactive stickers or third-party camera filters.
  - Meta may auto-apply templates to non-9:16 media; uploading native 9:16 avoids this.
  - Meta's developer blog: Reels ads built "vertical video (9:16) with audio, in the safe zone" are "even more powerful."

  — [Meta Marketing API docs: Reels ads](https://developers.facebook.com/documentation/ads-commerce/marketing-api/creative/reels-ads); [Meta for Developers blog, 2024-11-07 (pre-2025, likely still valid)](https://developers.facebook.com/blog/post/2024/11/07/unlock-the-power-of-reel-ads/)
- **[OFFICIAL via secondary, 2024–2025]**
  - Meta urges building for Reels (vertical, sound-on, fast hooks) rather than cropping existing assets.
  - Meta-reported: using **both speech and music** raises the likelihood of top-20% brand interest by 2.0x.
  - Meta's Reels guidance says native Reels ads can lift purchase intent up to 5.3x.
  - Adobe/Meta guidance: 9:16 + sound + at least one extra element (human presence, text overlay, voice-over, lo-fi, early hook) drove better engagement.

  — [Search Engine Land, native Reels ads purchase intent 5.3x](https://searchengineland.com/meta-native-reels-ads-can-lift-purchase-intent-5-3x-465615); [Social Media Today, Meta Reels tips](https://www.socialmediatoday.com/news/meta-shares-reels-tips-for-marketers/806808/); [Adobe Blog, 2024-11-04](https://blog.adobe.com/en/publish/2024/11/04/unlock-potential-reels-best-practices-for-creative-success-using-adobe-creative-cloud); [Search Engine Land, vertical formats](https://searchengineland.com/meta-ads-vertical-video-formats-452902)
- **[SINGLE]** Captions as a fallback for sound-off viewing; heavy logos or text at the open cut median CTR by ~15% in one brand analysis. — [Metricool Reels ads guide, 2026](https://metricool.com/facebook-reels-ads-guide/)

**AI-generated creative**
- **[OFFICIAL] Adoption.** ~10M advertisers used Meta's generative-AI creative tools in Q3 2026. A single cited case: a revised ad made with Meta AI Business Assistant hit 3x ROAS, 52% better than the original. — [ROIC Q3 2026 transcript](https://www.roic.ai/quote/META/transcripts/2026-year/3-quarter)
- **[CONTESTED] Performance.**
  - Meta case study: agency Nest Commerce's AI creative showed ~20% higher conversion rate (method/attribution undisclosed).
  - Digital Applied (Mar 2026): AI creative gets ~12% higher CTR on Meta; matches or beats human creative on ROAS below ~$100 AOV; human creative wins above it.
  - Academic study (Columbia/Harvard/TUM/CMU, via a Taboola page): higher AI-driven CTR did not reduce conversions.
  - Segwise/Hoox: AI-UGC reaches 85–110% of good human-UGC CTR, with the gap in conversion.

  — [PPC Land, Nest case study](https://ppc.land/meta-case-study-credits-nests-ai-ads-with-20-higher-conversion-rates/); [Digital Applied, 2026-03](https://www.digitalapplied.com/blog/ai-ad-creative-benchmark-2026-ctr-roas-data); [Taboola](https://www.taboola.com/marketing-hub/ai-ads-cost-efficiency/); [Segwise, 2026](https://segwise.ai/blog/ai-ugc-vs-human-ugc-meta-ads-roas-2026.md)
- **[CONTESTED / vendor-only] UGC vs. polished.** Claims range from "3–5x better conversion" to "10.38x conversion-rate lift," with no consistent method. — [Segwise summary of Spray Marketing / Emplifi figures](https://segwise.ai/blog/ai-ugc-vs-human-ugc-meta-ads-roas-2026.md)

**2026 format changes**
- **[SINGLE trade press, 2026]** One Meta ad can now carry up to 5 existing organic posts. — [PPC Land](https://ppc.land/one-meta-ad-can-now-carry-up-to-5-existing-posts/)
- **[SINGLE trade press, 2026]** Meta's AI creative "brand memory" solution is live. — [CTC](https://commonthreadco.com/blogs/coachs-corner/meta-ai-creative-solution-brand-memory-ecommerce-2026)

### Inferences
- For CPA, prioritize a steady flow of genuinely different concepts:
  - different problem framings;
  - personas;
  - use-case demos;
  - offer framing (newness, price anchoring, offers rank high in Motion's hit-rate data);
  - formats (talking head, screen-recording demo, static, carousel).

  Produce them natively in 9:16 with audio and captions.
- Use AI tools to multiply hooks and variants cheaply. For a digital product with a mid/high price, validate AI-made ads on conversion, not CTR.
- Since hook-rate thresholds are not official, benchmark hook and hold rate against your own account's distribution rather than a universal cut-off.

### Gaps
- No Meta-official definition or benchmark of hook rate, hold rate or creative fatigue (e.g., frequency thresholds) was found.
- No independent, methodologically transparent study of UGC vs. polished creative for software products was found.
- The CTC "1M creatives / 65% higher ROAS" study's original author and method were not identified.

---

## 5. Measurement and signal: CAPI + pixel, Event Match Quality, value optimization, attribution windows, optimization event choice at low volume, offline/value signals, incrementality

### Takeaway
Signal quality is officially tied to cost: Meta's docs say more reported conversions can lower cost per result. The size of the CAPI benefit comes from older Meta- or vendor-stated figures (~13%).

2026 brought two official attribution changes:
- **Jan 12, 2026:** 7-day-view and 28-day-view windows removed from the Ads Insights API.
- **Mar 2026:** "click-through" now requires a link click; other engagements moved to "engage-through" (1-day default).

Both reduce reported conversions without changing true performance, so any 2026 CPA comparison vs. 2025 needs care. Incrementality tools exist (Conversion Lift, the incremental attribution setting), but have spend/volume thresholds.

### Cited Findings

**Conversions API and Event Match Quality**
- **[OFFICIAL]** Event Match Quality (EMQ) indicates how well server-sent customer information matches events to Meta accounts. It is available only for web events.
  - "More reported conversions can help you decrease your cost per result."
  - Meta's Dataset Quality API exposes EMQ per event for monitoring and alerts.

  — [Meta Conversions API best practices](https://developers.facebook.com/docs/marketing-api/conversions-api/best-practices); [Meta Dataset Quality API](https://developers.facebook.com/docs/marketing-api/conversions-api/dataset-quality-api)
- **[SINGLE / vendor-relayed, date unclear, possibly pre-2025]** CAPI + Pixel together: ~13% lower cost per result on average, relayed by Funnel.io as a Meta figure. Funnel's page also shows an inconsistent 44% figure, so treat it with caution. A Tealium case reported 6% lower cost per booking for one retailer. — [Funnel.io](https://funnel.io/destinations/meta-conversions-api); [Tealium](https://tealium.com/?p=94971)
- **[SINGLE, 2026]** CTC: if Meta receives only ~80% of your purchase events, it is optimizing on incomplete data. In 2026 Meta launched AI pixel enrichment / one-click CAPI, removing much of the technical barrier (headline-level evidence). — [CTC, How Meta Actually Works 2026](https://commonthreadco.com/blogs/coachs-corner/how-meta-actually-works-2026); [CTC, one-click CAPI 2026](https://commonthreadco.com/blogs/coachs-corner/meta-ai-pixel-enrichment-one-click-capi-2026)

**Attribution changes in 2026**
- **[OFFICIAL + CONSENSUS 3+]** Meta announced on Oct 16, 2025 that from **Jan 12, 2026** the 7-day-view and 28-day-view windows would no longer be returned by the Ads Insights API.
  - Remaining windows: 1-day click, 7-day click, 28-day click (reporting only), 1-day engaged-view and 1-day view.
  - 28-day click survives only as a reporting comparison, not for optimization.

  — [Dataslayer, 2026](https://www.dataslayer.ai/blog/meta-ads-attribution-window-removed-january-2026); [Jetfuel, 2026](https://jetfuel.agency/meta-ads-attribution-settings-2026/); [Cookiebees, 2026](https://cookiebees.io/blog/meta-attribution-settings/); [Bloom Analytics, 2026](https://bloomanalytics.io/blog/meta-ads-attribution)
- **[OFFICIAL + CONSENSUS 3+]** From **March 2026** (one source: Mar 18):
  - Click-through attribution for website and in-store conversions counts **only link clicks**. Meta's "link click" still includes click-to-call, click-to-message and lead forms.
  - Likes, shares, saves and comments moved to **"engage-through" attribution** (renamed from engaged-view, now for all formats), on by default with a 1-day window. Advertisers can turn it off.
  - Meta's stated rationale is alignment with third-party tools such as GA.
  - Expect fewer click-attributed conversions.

  — [Meta Newsroom (BR), 2026-03](https://about.fb.com/br/news/2026/03/simplificando-a-mensuracao-de-anuncios-para-um-mundo-social-first/); [Search Engine Land](https://searchengineland.com/meta-introduces-click-and-engage-through-attribution-updates-470629); [AdExchanger](https://www.adexchanger.com/social-media/meta-has-a-new-way-to-measure-social-engagement-because-clicks-dont-cut-it/); [MediaPost](https://www.mediapost.com/publications/article/413207/meta-moves-beyond-clicks-adopts-new-attribution-m.html); [Jon Loomer](https://www.jonloomer.com/click-through-attribution-link-click/); [heise](https://heise.de/-11196743); [CTC, "Why your Meta ROAS dropped overnight"](https://commonthreadco.com/blogs/coachs-corner/why-your-meta-roas-dropped-overnight)
- **[CONTESTED]** The default attribution setting after the change is described either as 7-day click + 1-day engage-through + 1-day view, or as 7-day click + 1-day view. — [Cookiebees](https://cookiebees.io/blog/meta-attribution-settings/); [Bloom Analytics](https://bloomanalytics.io/blog/meta-ads-attribution)

**Incrementality**
- **[OFFICIAL feature + PARTIAL 2]** Meta's "incremental attribution" setting (2025) optimizes and reports on modeled incremental conversions. It is chosen at ad set creation and can't be changed after publishing.
  - Seer Interactive tested it on ~$1M spend.
  - One agency found ~13% of "non-incremental" conversions in its accounts were likely wasted spend, and cautions that platform self-reported incrementality deserves scrutiny.

  — [Seer Interactive](https://www.seerinteractive.com/insights/we-tested-metas-new-incremental-attribution-setting-on-1m-in-ad-spend.-heres-how-it-works); [Birch](https://bir.ch/blog/meta-incremental-attribution)
- **[PARTIAL 2, third-party; thresholds unconfirmed]** Meta Conversion Lift (Experiments): third-party guides cite eligibility around a campaign with ≥$5,000 spend in the past year. Some add ~500 optimized conversions. There is no extra charge. Small or new campaigns rarely yield reliable lift reads. — [Madgicx, incrementality testing](https://madgicx.com/blog/meta-incrementality-testing); [Triple Whale, conversion lift](https://www.triplewhale.com/blog/meta-conversion-lift-test.md); [Triple Whale KB](https://kb.triplewhale.com/en/articles/10605805-meta-conversion-lift-experiment)

**Optimization event at low volume**
- **[CONSENSUS 3+, vendor/agency; not Meta-numbered]** Below ~50 purchases per ad set per week, practitioners suggest optimizing for a higher-funnel event (Add to Cart / Initiate Checkout) and switching back to Purchase once volume builds.
  - Caveats: switching is a significant edit that resets learning. Upper-funnel optimization can find "action-takers" who don't buy (cost per ATC falls while cost per purchase barely moves).
  - Traffic objective is widely warned against: "tapping ads is a habit that correlates poorly with buying."

  — [WeltPixel](https://weltpixel.com/blogs/news/which-event-should-a-low-volume-shopify-store-optimize-for); [Madgicx](https://madgicx.com/answers/how-to-optimize-facebook-ads-for-conversions); [LeadEnforce](https://leadenforce.com/blog/when-meta-ads-optimize-for-the-wrong-conversion-event); [Accelerated Digital Media case study](https://www.accelerateddigitalmedia.com/insights/case-studies/optimizing-for-conversions-on-meta/)

### Inferences
- For a software/digital product, the practical stack is:
  - Pixel + CAPI, deduplicated, with hashed email/phone/external_id to lift EMQ;
  - a purchase event with value and currency;
  - a high-intent mid-funnel event (e.g., trial start, checkout initiated or account created) as the optimization fallback when purchases are below ~50/week.
- Judge 2026 performance on a consistent attribution setting, and preferably on backend revenue or blended CAC. The Jan and Mar 2026 changes mechanically lowered reported Meta conversions.

### Gaps
- No 2025–2026 Meta-official quantification of the CAPI cost-per-result benefit was found; the 13% figure is older and vendor-relayed.
- Value optimization (highest value / ROAS goal), and how Meta handles value signals for subscription/LTV products, was not well covered by sources found. Only a headline noted that Meta now lets Android app ads optimize for four weeks of in-app spending ([PPC Land](https://ppc.land/meta-lets-android-app-ads-chase-four-weeks-of-in-app-spending-not-one/)).
- Current official Conversion Lift eligibility thresholds were not confirmed from Meta.

---

## 6. Cost levers: bid strategies, seasonal CPM swings, landing page / conversion rate effects

### Takeaway
Meta's auction picks the ad with the highest "total value," combining:
- bid;
- estimated action rate (the probability of the optimized conversion);
- ad quality, which includes user feedback and post-click experience.

Improving conversion rate therefore lowers CPA twice: directly, and by raising the estimated action rate that wins cheaper auctions. On bidding, CTC's large dataset found ROAS-goal (min ROAS) bidding hit targets consistently, while cost caps missed more than half the time. This is a single firm's data. Q4 CPM inflation is real but smaller in 2025 data (~+8% YoY at BFCM) than folklore suggests. Meta's average price per ad was up 14% YoY in Q3 2026.

### Cited Findings

**Auction mechanics**
- **[OFFICIAL]** Meta's help documentation says the auction winner is the ad with the highest total value, not simply the highest bid. Total value combines bid, estimated action rates and ad quality.
  - Low-quality attributes such as engagement bait and sensationalized language reduce ad quality.
  - Meta publishes no exact equation; formulas circulating in blogs are illustrations.

  — [Instagram Help: How Instagram ads use machine learning](https://help.instagram.com/119516847899397); [RocketShip HQ](https://www.rocketshiphq.com/how-meta-ad-auction-works/); [Jon Loomer Pubcast, 2025-09-17](https://pubcast.jonloomer.com/how-the-meta-ad-auction-works/)

**Bid strategies**
- **[OFFICIAL]**
  - Highest volume (lowest cost without cap) is fully automated.
  - Cost per result goal (cost cap), bid cap and ROAS goal (`LOWEST_COST_WITH_MIN_ROAS`) are cost-control strategies.
  - Cost cap controls average CPA; bid cap limits the per-auction bid.

  — [Meta Marketing API: bid strategy overview](https://developers.facebook.com/documentation/ads-commerce/marketing-api/bidding/overview/bid-strategy); [TheOptimizer, 2026](https://theoptimizer.io/blog/meta-ads-bidding-in-2026-cost-cap-vs-bid-cap-and-when-to-use-each)
- **[SINGLE data study, 2026]** CTC's cost-control study found min-ROAS hit its target consistently, while cost per result goal (cost cap) met target less than half the time. CTC moved **bid cap** into its default slot in place of cost cap.
  - Sample descriptions conflict across CTC pages: "$200M across 253 accounts, Mar 2025–Jul 2026" vs. "$1.5B across 320 accounts" vs. "$3M sample, directional."
  - CTC sells Meta management services.

  — [CTC, Holiday & Faris cost-controls study](https://commonthreadco.com/blogs/coachs-corner/meta-cost-controls-study-taylor-holiday-andrew-faris); [CTC, Min ROAS vs cost per result](https://commonthreadco.com/blogs/coachs-corner/min-roas-vs-cost-per-result-meta-google-bidding-data); [CTC, debate transcript](https://commonthreadco.com/blogs/ecommerce-playbook/taylor-and-andrew-debate-cost-controls-we-ran-the-numbers); [CTC, $1.5B analysis](https://commonthreadco.com/blogs/ecommerce-playbook/we-analyzed-1-5-billion-in-meta-spend-heres-what-we-found); [CTC, cost controls & Andromeda 2025](https://commonthreadco.com/blogs/sharpen-your-skills/facebook-ads-cost-controls-andromeda-2025)
- **[PARTIAL 2, agency]** Start cost caps ≥~20% above the observed lowest-cost CPA. Raise bid caps 20–30% when delivery stalls. Changing bid strategy restarts learning, so avoid switching right before peak season. — [TheOptimizer, 2026](https://theoptimizer.io/blog/meta-ads-bidding-in-2026-cost-cap-vs-bid-cap-and-when-to-use-each); [LeadEnforce](https://leadenforce.com/blog/lowest-cost-vs-cost-cap-vs-bid-cap-when-each-strategy-actually-works)
- **[SINGLE, 2026]** CTC on "budget liquidity": the system needs freedom to spend into high-value moments and pull back in expensive ones. This argues against tight caps and rigid ad-set budgets. — [CTC, 2026](https://commonthreadco.com/blogs/coachs-corner/how-meta-actually-works-2026)

**Seasonal CPMs**
- **[SINGLE data study, BFCM 2025]** Triple Whale (33,000+ shops, ~$607M ad spend):
  - Meta BFCM CPM ~$22.26, **+7.6–7.8% YoY**;
  - Meta CPA $34.06 (+2.2%);
  - Meta ROAS 2.26 (+3.2%);
  - Meta held 67.6% of tracked spend;
  - by comparison, Google CPM +10.6% and Google CPA +34%.

  — [Triple Whale, Facebook ads BFCM](https://www.triplewhale.com/blog/facebook-ads-bfcm); [Triple Whale, BFCM ads](https://www.triplewhale.com/blog/bfcm-ads); [Triple Whale, Black Friday strategy](https://www.triplewhale.com/blog/black-friday-marketing-strategy); [TechIntelPro summary](https://techintelpro.com/news/Marketing/E-commerce/triple-whales-2025-bfcm-report-ai-powers-ecommerce-efficiency)
- **[OFFICIAL]** Meta's average price per ad was +14% YoY and impressions +10% in Q3 2026, so the cost floor is rising. — [Meta Q3 2026 transcript PDF](https://www.medianama.com/wp-content/uploads/2026/10/META-Q3-2026-Earnings-Call-Transcript.pdf)
- **[SINGLE, 2026]** Threads ads became a default placement for all advertisers in late Oct 2026. This expands inventory under Advantage+ placements. — [CTC](https://commonthreadco.com/blogs/coachs-corner/meta-is-making-threads-ads-the-default-placement-for-all-advertisers-this-week-what-ecommerce-brands-must-do-before-october-26)
- **[OFFICIAL, self-reported, older]** Meta has claimed Advantage+ placements deliver ~11.7% lower cost per action on average. Its 2022 launch study claimed Advantage+ shopping drove 12% lower cost per purchase across 15 A/B tests (2022, possibly outdated). — [Madgicx summary](https://madgicx.com/blog/advantage-plus); [Meta Newsroom, 2022-08](https://about.fb.com/news/2022/08/introducing-new-automation-tools-to-increase-sales-and-drive-growth/)

### Inferences
- For most advertisers, default to highest volume or a ROAS goal. Use cost/bid caps only with headroom and re-set them before Q4.
- Expect BFCM CPM inflation. Non-retail products (e.g., software) may benefit from pulling back spend during the BFCM peak, then pushing in early Q1 when CPMs fall. This is an inference; no 2026 Q1 data was found.
- Faster, higher-converting landing pages should lower CPA through two channels:
  - the direct conversion-rate effect;
  - a higher estimated action rate and better post-click quality signals in the auction.

### Gaps
- No Meta-official statement quantifying the effect of landing-page speed on delivery or ad quality was found.
- No reliable Q4 2026 BFCM CPM dataset existed yet (as of Dec 13, 2026). A "Q4 CPMs 30–60% higher" range appeared in one agency snippet with no traceable source.
- No independent replication of CTC's bid-strategy findings was found.

---

## 7. Small advertisers with low conversion volume; digital products (software sold online) with global audiences

### Takeaway
Meta's own Oct 2026 formula makes the constraint explicit: weekly budget ÷ (CPA × 50) = the number of ad sets you can support.

Example: a small software seller spending $1,500/week at a $60 CPA supports **0.5** ad sets on purchase optimization. It cannot exit learning on purchases, even with a single ad set. Evidence-backed options:
- consolidate to one campaign / one ad set;
- optimize for a higher-volume, high-intent event (trial start, checkout initiated) while sending purchase value via CAPI;
- rely on creative diversity rather than targeting;
- use the native creative-testing tool rather than many ad sets.

### Cited Findings
- **[OFFICIAL, Oct 2026]** The ~28% higher cost per purchase for ad sets under ~50 weekly conversions, and the ad-set capacity formula, are covered in Section 2. — [PPC Land, 2026-10-25](https://ppc.land/meta-says-ad-sets-under-50-weekly-conversions-cost-28-more-per-purchase/)
- **[SINGLE, 2026]** B2B commentary: "B2B does not produce 50 of anything in a week." Low-volume ad sets are usually low-budget ad sets, so the remedy is fewer ad sets and/or a higher-volume event, not just more budget. — [Mobilocard, 2026](https://www.mobilocard.com/news/the-fifty-conversion-threshold-b2b-cannot-clear)
- **[CONSENSUS 3+]** Fallback events when purchases are below ~50/week, with the trade-off that upper-funnel events can attract non-buyers. — see Section 5: [WeltPixel](https://weltpixel.com/blogs/news/which-event-should-a-low-volume-shopify-store-optimize-for); [Madgicx](https://madgicx.com/answers/how-to-optimize-facebook-ads-for-conversions); [LeadEnforce](https://leadenforce.com/blog/when-meta-ads-optimize-for-the-wrong-conversion-event)
- **[SINGLE, subscription-app practitioners]** For subscription and app products: test fast, don't wait for statistical significance, and use structured testing frameworks. — [RevenueCat](https://www.revenuecat.com/blog/growth/7-meta-ad-testing-frameworks-for-subscription-apps)
- **[PARTIAL 2]** Below ~$10–20K/month spend, consolidate into very few ad sets. Worked example: 10 ad sets at $100/day total with a $20 CPA produce ~3.5 events per ad set per week, far below 50. — [Capconvert, 2026](https://www.capconvert.com/learn/blog/meta-ads-account-structure-2026); [AdLibrary, 2026](https://adlibrary.com/posts/meta-campaign-structure)
- **[OFFICIAL, SMB anecdote, Q2 2026]** Meta cited an SMB seeing +13% incremental purchases and +16% add-to-cart conversions after moving to Advantage+ sales campaigns. This is a single example, not an average. — [Meta Q2 2026 transcript PDF](https://www.medianama.com/wp-content/uploads/2026/07/META-Q2-2026-Earnings-Call-Transcript.pdf)
- **[PARTIAL 2, thresholds unconfirmed]** Conversion Lift studies need roughly ≥$5K campaign spend (and possibly ~500 conversions). Small advertisers may not get reliable lift reads and should lean on holdout logic or blended metrics. — [Madgicx](https://madgicx.com/blog/meta-incrementality-testing); [Triple Whale](https://www.triplewhale.com/blog/meta-conversion-lift-test.md)

### Inferences
- **Volume**
  - Run one Advantage+ sales campaign (or a manual sales campaign with Advantage+ audience) with one broad ad set.
  - Optimize for the deepest event that reaches roughly 50/week. For software, trial-start or checkout-initiated beats Add to Cart.
  - Send purchase and value events via CAPI so the model learns which users pay.
- **Global audiences**
  - Location and language are hard constraints, and CPMs vary widely by country. A worldwide broad campaign will likely drift toward cheap-CPM geos.
  - If those geos convert poorly for a paid product, split by country tier (each tier sized with Meta's formula) or exclude low-value regions.
  - This is inferred from the auction mechanics and hard constraints above; no 2025–2026 source specifically tested it.
- **Creative**
  - Localize concepts (language, currency, use-case) as a form of creative diversity rather than building separate interest-targeted ad sets.

### Gaps
- No 2025–2026 source specifically studied Meta ads for downloadable software or digital products with global audiences: country-tier splitting, currency/pricing effects, or trial-to-paid value optimization.
- No official Meta guidance was found on minimum viable daily budget per ad set for 2026.
