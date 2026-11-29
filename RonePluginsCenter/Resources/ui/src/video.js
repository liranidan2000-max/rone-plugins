// ---- Video guides: in the Center's own small player, or on YouTube in the browser ----
// A customer asked (support thread, 29.11.2026) to watch the guides "tiny in window" while he
// works; Liran: both ways, the customer picks. The choice lives in prefs.videoMode
// ('center' | 'browser'); App registers the handler, every view calls openVideo().
// No bridge import here: the helpers stay plain functions the node tests can load.

// The 11-character video id of any YouTube link we hand out (watch, youtu.be,
// shorts, embed, live). Anything else is not playable here and goes to the browser.
export function youtubeId (url) {
  try {
    const u = new URL(String(url || ''))
    const host = u.hostname.replace(/^www\.|^m\./, '')
    let id = ''
    if (host === 'youtu.be') id = u.pathname.slice(1).split('/')[0]
    else if (host === 'youtube.com' || host === 'youtube-nocookie.com' || host === 'music.youtube.com') {
      if (u.pathname === '/watch') id = u.searchParams.get('v') || ''
      else {
        const m = u.pathname.match(/^\/(?:shorts|embed|live|v)\/([^/?#]+)/)
        if (m) id = m[1]
      }
    }
    return /^[A-Za-z0-9_-]{11}$/.test(id) ? id : ''
  } catch { return '' }
}

// The start second of a link (?t=90, ?t=1m30s, ?start=90); 0 when it has none.
export function youtubeStart (url) {
  try {
    const u = new URL(String(url || ''))
    const raw = u.searchParams.get('t') || u.searchParams.get('start') || ''
    if (/^\d+$/.test(raw)) return Number(raw)
    const m = raw.match(/^(?:(\d+)h)?(?:(\d+)m)?(?:(\d+)s)?$/)
    if (!m || !raw) return 0
    return (Number(m[1] || 0) * 3600) + (Number(m[2] || 0) * 60) + Number(m[3] || 0)
  } catch { return 0 }
}

// The player page. enablejsapi + origin let the page hear the player say "ready" or "error",
// so a video YouTube will not play inside an app is caught and sent to the browser instead.
export function embedUrl (id, start = 0, origin = '') {
  const q = new URLSearchParams({ autoplay: '1', rel: '0', modestbranding: '1', playsinline: '1', enablejsapi: '1' })
  if (start > 0) q.set('start', String(Math.floor(start)))
  if (origin && /^https?:\/\//.test(origin)) q.set('origin', origin)
  return `https://www.youtube-nocookie.com/embed/${id}?${q}`
}

// The YouTube page of a video, at a second (where the small player was when the person chose the browser).
export function watchUrl (id, at = 0) {
  return `https://www.youtube.com/watch?v=${id}` + (at >= 1 ? `&t=${Math.floor(at)}s` : '')
}

// App sets the handler while it renders, so it is there before any click.
let handler = null
export function setVideoHandler (fn) { handler = fn }

// where: undefined = the person's choice in Settings, 'center' / 'browser' = this click only.
export function openVideo (url, title = '', where) {
  if (handler) handler(url, title, where)
}

// What a click does: 'center' (the small player) or 'browser'. A link that is not a
// YouTube video always goes to the browser.
export function videoTarget (url, mode, where) {
  if (!youtubeId(url)) return 'browser'
  const pick = where || mode
  return pick === 'browser' ? 'browser' : 'center'
}
