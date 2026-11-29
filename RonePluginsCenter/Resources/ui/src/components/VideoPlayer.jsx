import React, { useEffect, useRef, useState } from 'react'
import { Icon } from './ui'
import { embedUrl, watchUrl, youtubeId, youtubeStart } from '../video'

// The small video player: floats in the corner and keeps playing while the person moves
// between tabs (it lives in App, not in a view). BIGGER turns it into a centred window,
// YOUTUBE hands the video to the browser at the second it reached, X closes it.
// One iframe for both sizes, so changing size never restarts the video.
const PLAYER_ORIGIN = 'https://www.youtube-nocookie.com'
const READY_WAIT_MS = 12000   // no word from the player by then = YouTube will not play it inside the app

export default function VideoPlayer ({ t, video, lifted, onBrowser, onClose }) {
  const frame = useRef(null)
  const at = useRef(0)
  const [big, setBig] = useState(false)
  const [state, setState] = useState('loading')   // loading | ready | failed

  const id = video ? youtubeId(video.url) : ''
  const start = video ? youtubeStart(video.url) : 0

  // A new video starts small and listens again.
  useEffect(() => { setBig(false); setState('loading'); at.current = start }, [video?.url, video?.key])

  // The player's own messages (enablejsapi): ready, the second it is at, errors.
  useEffect(() => {
    if (!id) return
    const onMsg = (e) => {
      if (e.origin !== PLAYER_ORIGIN || !frame.current || e.source !== frame.current.contentWindow) return
      let d = e.data
      if (typeof d === 'string') { try { d = JSON.parse(d) } catch { return } }
      if (!d || typeof d !== 'object') return
      if (d.event === 'onReady' || d.event === 'initialDelivery' || d.event === 'infoDelivery') setState(s => s === 'failed' ? s : 'ready')
      if (d.event === 'onError') setState('failed')
      const ct = d.info && typeof d.info.currentTime === 'number' ? d.info.currentTime : null
      if (ct !== null) at.current = ct
    }
    window.addEventListener('message', onMsg)
    const timer = setTimeout(() => setState(s => s === 'loading' ? 'failed' : s), READY_WAIT_MS)
    return () => { window.removeEventListener('message', onMsg); clearTimeout(timer) }
  }, [id, video?.key])

  // Escape: a big player goes back to small, a small one closes.
  useEffect(() => {
    if (!id) return
    const onKey = (e) => {
      if (e.key !== 'Escape') return
      if (document.querySelector('[role="dialog"]')) return   // a dialog on top owns Escape
      e.stopPropagation()
      if (big) setBig(false); else onClose()
    }
    window.addEventListener('keydown', onKey, true)
    return () => window.removeEventListener('keydown', onKey, true)
  }, [id, big, onClose])

  if (!video || !id) return null

  // Ask the player to report back (the YouTube iframe protocol: "listening" once it has loaded).
  const listen = () => {
    try { frame.current?.contentWindow?.postMessage(JSON.stringify({ event: 'listening', id: 1, channel: 'widget' }), PLAYER_ORIGIN) } catch {}
  }
  const toBrowser = () => {
    try { frame.current?.contentWindow?.postMessage(JSON.stringify({ event: 'command', func: 'pauseVideo', args: [] }), PLAYER_ORIGIN) } catch {}
    onBrowser(watchUrl(id, at.current))
  }

  const origin = typeof window !== 'undefined' ? window.location.origin : ''
  const shell = big
    ? 'fixed z-[56] left-1/2 top-1/2 -translate-x-1/2 -translate-y-1/2 w-[min(920px,calc(100vw-64px))]'
    : `fixed z-[56] right-5 w-[400px] max-w-[calc(100vw-40px)] ${lifted ? 'bottom-[92px]' : 'bottom-5'}`

  return (
    <>
      {big && <div className="fixed inset-0 z-[55] bg-black/60" onClick={() => setBig(false)} aria-hidden="true" />}
      <div role="region" aria-label={video.title || t('detail.video')}
           className={`${shell} rounded-[14px] overflow-hidden border border-rone-border-2 bg-[#0F1114] shadow-[0_24px_60px_-14px_rgba(0,0,0,.85)]`}>
        <div className="flex items-center gap-1 pl-3 pr-1.5 h-[38px] border-b border-rone-border bg-rone-drawer">
          <Icon.learn className="w-4 h-4 flex-none text-rone-text-dim" />
          <span className="flex-1 min-w-0 truncate text-[12.5px] font-bold text-rone-text-primary">{video.title || t('detail.video')}</span>
          <button className="btn btn-ghost btn-sm" onClick={toBrowser} title={t('vid.openYt')}>
            <Icon.open className="w-3 h-3" />{t('vid.youtube')}
          </button>
          <button className="p-1.5 rounded-[7px] text-rone-text-dim hover:text-rone-text-primary hover:bg-white/5"
                  onClick={() => setBig(b => !b)} aria-label={big ? t('vid.smaller') : t('vid.bigger')} title={big ? t('vid.smaller') : t('vid.bigger')}>
            {big ? <Shrink className="w-4 h-4" /> : <Grow className="w-4 h-4" />}
          </button>
          <button className="p-1.5 rounded-[7px] text-rone-text-dim hover:text-rone-text-primary hover:bg-white/5"
                  onClick={onClose} aria-label={t('vid.close')} title={t('vid.close')}>
            <Icon.close className="w-4 h-4" />
          </button>
        </div>
        <div className="relative w-full" style={{ aspectRatio: '16 / 9' }}>
          <iframe ref={frame} key={id + ':' + (video.key || 0)} src={embedUrl(id, start, origin)} title={video.title || 'YouTube'}
                  onLoad={listen} className="absolute inset-0 w-full h-full border-0"
                  allow="autoplay; encrypted-media; picture-in-picture; fullscreen" allowFullScreen
                  referrerPolicy="strict-origin-when-cross-origin" />
          {state === 'failed' && (
            <div className="absolute inset-0 flex flex-col items-center justify-center gap-3 p-5 text-center bg-[#0F1114]">
              <p className="m-0 text-[13px] text-rone-text-secondary">{t('vid.cant')}</p>
              <button className="btn btn-pri btn-sm" onClick={toBrowser}><Icon.open className="w-3 h-3" />{t('vid.openYt')}</button>
            </div>
          )}
        </div>
      </div>
    </>
  )
}

const P = { fill: 'none', stroke: 'currentColor', strokeWidth: 2, strokeLinecap: 'round', strokeLinejoin: 'round' }
const Grow = (p) => <svg viewBox="0 0 24 24" {...P} {...p}><path d="M14 4h6v6M10 20H4v-6M20 4l-6.5 6.5M4 20l6.5-6.5" /></svg>
const Shrink = (p) => <svg viewBox="0 0 24 24" {...P} {...p}><path d="M20 10h-6V4M4 14h6v6M14 10l6.5-6.5M10 14l-6.5 6.5" /></svg>
