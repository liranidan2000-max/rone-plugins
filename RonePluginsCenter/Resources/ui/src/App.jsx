import React, { useCallback, useEffect, useMemo, useRef, useState } from 'react'
import { api, callNative, onEvent, openExternal, isDevMode, devScenario, mockPlugins, mockAccount, mockDaws, mockTips, mockAnnouncements, mockBanners, mockFriend, mockUpsell } from './bridge'
import Sidebar from './components/Sidebar'
import TopBar from './components/TopBar'
import InstallDock from './components/InstallDock'
import Toasts from './components/Toasts'
import Onboarding from './components/Onboarding'
import ManualDialog from './components/ManualDialog'
import AnnouncementModal from './components/AnnouncementModal'
import UpsellModal from './components/UpsellModal'
import GiftModal from './components/GiftModal'
import { giftLive, giftPopupKey } from './gift'
import CenterApplying from './components/CenterApplying'
import VideoPlayer from './components/VideoPlayer'
import { setVideoHandler, videoTarget } from './video'
import { growTo } from './press'
import LibraryView from './views/LibraryView'
import UpdatesView from './views/UpdatesView'
import DetailView, { stepsFor } from './views/DetailView'
import { dawOf } from './daws'
import RackView from './views/RackView'
import LearnView from './views/LearnView'
import SettingsView from './views/SettingsView'
import AccountView from './views/AccountView'
import SupportView from './views/SupportView'
import { makeT, LOCALES } from './i18n'
import { usePrefs, prefersReducedMotion } from './prefs'
import { playDone, playSwell } from './sounds'
import { productKey, ownedProductIds } from './ownership'
import { pickAnnouncement, rememberAnnouncement } from './announcements'
import { isBusy, isInstalled, shortName, updatable, accentOf } from './catalog'
import { translateStatus, installErrorText } from './messages'

const DEV = isDevMode()
// A test build only (VITE_GIFT_TEST=1 npm run build): Liran's accounts hold everything, so the page draws them as an account
// that owns nothing. A normal build has this as `false` and the code below it is dropped.
const GIFT_TEST = import.meta.env.VITE_GIFT_TEST === '1'
const giftTestLicense = (x) => ({ ...x, licensed: false })
const giftTestAccount = (x) => ({ ...x, licensed: false, owned: [], passSource: '' })

// The dev preview's e-mail sign-in (?as=guest): any address with the password "rone", so the Account page's check
// and its shake on a wrong password can be seen without the native side.
// Preview: an e-mail with "new" in it plays a new computer (a mailed code first; the right code is 123456).
async function devSignIn (email, password, code) {
  await new Promise(res => setTimeout(res, 800))
  if (password !== 'rone') return { ok: false, message: 'Wrong e-mail or password.' }
  if (/new/i.test(email) && !code) return { ok: false, error: 'code_required', message: '' }
  if (/new/i.test(email) && code !== '123456') return { ok: false, error: 'code_wrong', message: '' }
  return { ok: true, account: { signedIn: true, licensed: false, email, name: '', plan: 'none', owned: [], passSource: '', message: '' } }
}

export default function App () {
  const [prefs, setPrefs] = usePrefs()
  const t = useMemo(() => makeT(prefs.lang), [prefs.lang])
  const locale = LOCALES[prefs.lang] || 'en-US'
  const reduced = prefersReducedMotion(prefs)

  const [plugins, setPlugins] = useState([])
  const [loading, setLoading] = useState(true)
  const [realLicense, setLicense] = useState({ licensed: false, customerName: '', licenseKey: '', message: '' })
  const license = useMemo(() => (GIFT_TEST ? giftTestLicense(realLicense) : realLicense), [realLicense])
  const [realAccount, setAccount] = useState({ signedIn: false, licensed: false, email: '', name: '', plan: 'none', deviceLimit: 2, owned: [], passSource: '', message: '' })
  const account = useMemo(() => (GIFT_TEST ? giftTestAccount(realAccount) : realAccount), [realAccount])
  const [manifest, setManifest] = useState({ offline: false, loaded: false, syncedAt: 0 })
  const [tips, setTips] = useState([])
  const [daws, setDaws] = useState([])
  const [platform, setPlatform] = useState('windows')
  const [appVersion, setAppVersion] = useState('')
  const [centerUpdate, setCenterUpdate] = useState(null)
  // When the Mac's Center began installing its own update (0 = not now): CenterApplying shows the clock.
  const [centerApplying, setCenterApplying] = useState(0)
  // Which step of it (support #107): open / replace / restart, '' before the first one.
  const [centerStep, setCenterStep] = useState('')
  const platformRef = useRef(platform)
  platformRef.current = platform

  const [view, setView] = useState('library')
  const [detailId, setDetailId] = useState(null)
  const [returnView, setReturnView] = useState('library')
  const [query, setQuery] = useState('')
  const [cat, setCat] = useState('all')
  const [sort, setSort] = useState('yours')
  const [libTab, setLibTab] = useState('all')   // the library's tab: all / updates / new / installed / not

  const [toasts, setToasts] = useState([])
  const [manualPlugin, setManualPlugin] = useState(null)
  const [video, setVideo] = useState(null)   // { url, title, key } while the small player is open
  const closeVideo = useCallback(() => setVideo(null), [])
  const [announcement, setAnnouncement] = useState(null)
  // This account's own prices from roneaudio.com/api/v1/upsell (null = none): { offer, owner, links }
  const [upsell, setUpsell] = useState(null)
  const [upsellShown, setUpsellShown] = useState(null)
  const [upsellTick, setUpsellTick] = useState(0)
  // The $20 gift toward a first plugin (gift.js): running, or null. giftShown = its popup is up.
  const gift = giftLive(upsell?.gift)
  const [giftShown, setGiftShown] = useState(false)
  const [onboardingOpen, setOnboardingOpen] = useState(false)

  const catLabel = useCallback((c) => t('cat.' + c), [t])
  const scroller = useRef(null)

  // ---- toasts ----
  const addToast = useCallback((toast) => {
    const id = Date.now() + Math.random()
    const x = typeof toast === 'string' ? { text: toast, type: 'info' } : toast
    // The same words twice in a row (a message repeated by the backend) show once.
    setToasts(prev => prev.some(y => y.text === x.text && y.title === x.title) ? prev : [...prev.slice(-3), { id, ...x }])
    // A "To fix it: ..." line stays until it is closed (audit R032).
    if (!x.sticky) setTimeout(() => setToasts(prev => prev.filter(y => y.id !== id)), x.ms ? x.ms : x.steps ? 12000 : x.type === 'error' ? 9000 : 5000)
  }, [])
  const removeToast = useCallback((id) => setToasts(prev => prev.filter(x => x.id !== id)), [])

  // ---- ownership (LIFETIME licences travel on the plugin object) ----
  const ownedIds = useMemo(() => ownedProductIds(account.owned), [account.owned])
  const ownedKeys = useMemo(() => new Set(ownedIds.map(productKey)), [ownedIds])
  // Each plugin as this page shows it: owned or not, and described in the user's language.
  // A plugin this owner lacks also carries their price (catalog.js priceOf reads it): the 24-hour $19 offer or the owner price.
  const myPrices = useMemo(() => {
    const m = new Map()
    if (!upsell) return m
    for (const [id, x] of Object.entries(upsell.owner?.prices || {})) m.set(productKey(id), { ownerPrice: x.price })
    // the $19 "one more" after a purchase, or the first-plugin offer of an account that owns nothing yet
    for (const o of [upsell.offer, upsell.first]) {
      if (o && Date.parse(o.endsAt) > Date.now()) m.set(productKey(o.product), { ...(m.get(productKey(o.product)) || {}), offerPrice: o.price, offerEndsAt: o.endsAt })
    }
    for (const [id, x] of Object.entries(giftLive(upsell.gift)?.prices || {})) m.set(productKey(id), { giftPrice: x.price })
    return m
  }, [upsell, upsellTick])
  // RONE's own apps (the manifest's "apps": RONE VST MANAGER) are not plugins: they leave the catalog and
  // come back as one gift card, shown only to a customer (the backend decides `unlocked`) where this
  // platform has an installer (`installable`; RONE VST MANAGER went out on Windows first).
  const catalog = useMemo(() => plugins.filter(p => p.kind !== 'app'), [plugins])
  const vstmApp = useMemo(() => plugins.find(p => p.kind === 'app') || null, [plugins])
  const giftApp = useMemo(() => plugins.find(p => p.kind === 'app' && p.unlocked && p.installable !== false) || null, [plugins])
  const tagged = useMemo(() => catalog.map(p => {
    const d = p.i18n?.[prefs.lang]?.description
    const q = d ? { ...p, description: d } : p
    if (ownedKeys.has(productKey(p.id))) return { ...q, owned: true }
    const mine = myPrices.get(productKey(p.id))
    return mine ? { ...q, ...mine } : q
  }), [catalog, ownedKeys, prefs.lang, myPrices])
  const localTips = useMemo(() => tips.map(x => ({ ...x, text: (typeof x.i18n?.[prefs.lang] === 'string' && x.i18n[prefs.lang]) || x.text })), [tips, prefs.lang])
  const ownedPlugins = useMemo(() => tagged.filter(p => p.owned), [tagged])
  const access = useMemo(() => ({ licensed: !!license.licensed, signedIn: !!account.signedIn }), [license.licensed, account.signedIn])
  // RONE VST MANAGER's update rides with the plugins' (19.11.2026): counted, listed under Updates and in
  // Update all. The backend already decided it may be updated (`unlocked`), so here it counts as owned.
  const updatesPool = useMemo(() => giftApp ? [...tagged, { ...giftApp, owned: true }] : tagged, [tagged, giftApp])
  const ups = updatable(updatesPool, access)
  const dawId = prefs.daw || daws[0]?.id || null
  const dawName = dawOf(daws, dawId)?.name || t('daw.generic')

  // ---- navigation ----
  const viewRef = useRef(view)
  viewRef.current = view
  const navigate = useCallback((v) => {
    setView(v)
    if (v !== 'detail') setReturnView(v)
    if (v === 'library') setCat('all')
    requestAnimationFrame(() => scroller.current?.scrollTo?.({ top: 0 }))
  }, [])
  // The card grows into the plugin's page (press.js growTo, the one button language); back, the unit goes back into it.
  const openDetail = useCallback((id) => {
    const top = () => scroller.current?.scrollTo?.({ top: 0 })
    growTo(() => {
      setDetailId(id)
      setView(cur => { if (cur !== 'detail') setReturnView(cur); return 'detail' })
    }, id, true, top)
    requestAnimationFrame(top)
  }, [])
  const closeDetail = () => growTo(() => navigate(returnView), detailId, false)

  // ---- what an install that just finished says ----
  const announceInstalled = useCallback((plugin, version) => {
    if (prefs.sounds) playDone()
    addToast({
      type: 'success', accent: plugin ? accentOf(plugin) : undefined,
      title: t('msg.installedTitle', { name: 'RONE ' + (plugin ? shortName(plugin) : '') + (version ? ' ' + version : '') }),
      text: t('msg.installedIn', { daw: dawName }),
      steps: stepsFor(t, dawId, plugin ? shortName(plugin) : ''),
    })
  }, [prefs.sounds, addToast, t, dawId, dawName])

  // ---- load ----
  useEffect(() => {
    async function init () {
      if (DEV) {
        const sc = devScenario()
        setPlugins(mockPlugins(sc))
        const acct = mockAccount(sc)
        setAccount(acct)
        setLicense({ licensed: acct.licensed, customerName: acct.name, licenseKey: '', message: '' })
        setManifest({ offline: new URLSearchParams(location.search).has('offline'), loaded: true, syncedAt: Date.now() - 60000 })
        setTips(mockTips); setDaws(mockDaws)
        if (new URLSearchParams(location.search).has('centerupdate')) setCenterUpdate('2.0.1.250')
        if (new URLSearchParams(location.search).has('mac')) setPlatform('mac')   // the Mac-only rows
        if (new URLSearchParams(location.search).has('applying')) setCenterApplying(Date.now() - 42000)   // the Mac update clock
        setLoading(false)
        return
      }
      try { const lic = await api.getLicenseStatus(); if (lic) setLicense(lic) } catch {}
      try { const acct = await api.getAccountStatus(); if (acct) setAccount(acct) } catch {}
      try { const v = await api.getAppVersion(); if (v?.platform) setPlatform(v.platform); if (v?.version) setAppVersion(v.version) } catch {}
      try {
        const r = await api.getPlugins()
        if (r?.plugins) setPlugins(r.plugins)
        if (r?.manifest) setManifest(r.manifest)
        if (Array.isArray(r?.tips)) setTips(r.tips)
        if (r?.centerUpdate?.version) setCenterUpdate(r.centerUpdate.version)
        if (r?.navigate) handleNavigateTo(r.navigate)
      } catch {}
      setLoading(false)
      try { const d = await api.getDaws(); if (Array.isArray(d)) setDaws(d) } catch {}
    }
    init()
  }, [])

  // ---- first launch ----
  useEffect(() => {
    if (loading) return
    if (!prefs.onboarded && (!DEV || new URLSearchParams(location.search).has('onboarding'))) setOnboardingOpen(true)
  }, [loading])

  // ---- events from the Center ----
  const handleNavigateTo = useCallback((to) => {
    if (typeof to !== 'string') return
    if (to.startsWith('plugin:')) openDetail(to.slice(7))
    else if (to === 'updates') navigate('updates')
  }, [openDetail, navigate])

  const pluginsRef = useRef(plugins)
  pluginsRef.current = tagged
  const giftRef = useRef(giftApp)
  giftRef.current = giftApp
  const updatesRef = useRef(updatesPool)
  updatesRef.current = updatesPool

  // The rules live in messages.js (tested there); an install that finished gets
  // its own toast with the DAW steps.
  const translateMessage = useCallback((m) => {
    if (m?.code === 'installed') {
      const params = m.params || {}
      const gift = giftRef.current
      if (gift && gift.id === params.id) {
        if (prefs.sounds) playDone()
        return { type: 'success', title: t('msg.installedTitle', { name: gift.name }), text: t('gift.installedText') }
      }
      const plugin = pluginsRef.current.find(x => x.id === params.id)
      announceInstalled(plugin, (params.version || '').split('.').slice(0, 3).join('.'))
      return null
    }
    return translateStatus(m, t)
  }, [t, announceInstalled, prefs.sounds])

  const translateRef = useRef(translateMessage)
  translateRef.current = translateMessage

  useEffect(() => {
    if (DEV) return
    onEvent('pluginsUpdated', (d) => { if (d?.plugins) setPlugins(d.plugins) })
    onEvent('downloadProgress', (d) => {
      if (!d?.pluginId) return
      setPlugins(prev => prev.map(p => p.id === d.pluginId ? { ...p, downloadProgress: d.progress, status: 'downloading' } : p))
    })
    onEvent('manifestState', (d) => { if (d) setManifest(d) })
    onEvent('licenseChanged', (d) => { if (d) setLicense(prev => ({ ...prev, ...d })) })
    onEvent('accountChanged', (d) => { if (d) setAccount(d) })
    onEvent('licenseActivationResult', (d) => {
      if (!d) return
      setLicense(prev => ({ ...prev, licensed: d.success || false, customerName: d.customerName || prev.customerName, message: d.message || '' }))
      if (!d.success) addToast({ text: d.message || 'Activation failed', type: 'error' })
    })
    onEvent('licenseDeactivationResult', (d) => { if (d?.success) setLicense({ licensed: false, customerName: '', licenseKey: '', message: d.message || '' }) })
    onEvent('statusMessage', (d) => {
      if (!d?.text) return
      // A Mac Center installing its own update says so with a running clock instead of a toast
      // that is gone in five seconds (support #107); any word on how it ended takes the clock away.
      if (d.code === 'center_update_restarting' && platformRef.current === 'mac') { setCenterStep(''); setCenterApplying(Date.now()); return }
      if (/^center_update_(manual|failed|from_dmg|declined|unfinished|unpack_failed)$/.test(d.code || '')) setCenterApplying(0)
      const x = translateRef.current(d)
      if (x) addToast(x)
    })
    onEvent('centerUpdateAvailable', (d) => { if (d?.version) setCenterUpdate(d.version) })
    onEvent('centerUpdateProgress', (d) => { if (d?.step) setCenterStep(String(d.step)) })
    onEvent('navigate', (d) => handleNavigateTo(d?.to))
    // Behind the DAW nothing animates (index.css .app-idle).
    onEvent('windowActive', (d) => document.documentElement.classList.toggle('app-idle', d?.active === false))
  }, [])

  // ---- the Center updates itself, once per version, and never mid-install (the backend waits) ----
  const centerTried = useRef(null)
  useEffect(() => {
    if (!centerUpdate || DEV || centerTried.current === centerUpdate) return
    centerTried.current = centerUpdate
    const key = 'centerAutoTried:' + centerUpdate
    let tried = false
    try { tried = localStorage.getItem(key) === '1' } catch {}
    if (tried) return
    try { localStorage.setItem(key, '1') } catch {}
    setTimeout(() => api.applyCenterUpdate().catch(() => {}), 2200)
  }, [centerUpdate])

  // ---- the RONE sound (finish line, 22.11.2026): once per Center version, as the window comes up ----
  // The first launch and the first open after an update. The page lives only while the window is
  // on screen (Main.cpp syncPage), so a Center that starts or updates in the tray stays silent
  // until it is opened. A Center about to update itself waits for the new version's open.
  // Settings > Startup sound turns it off.
  const swellDone = useRef(false)
  useEffect(() => {
    if (DEV || loading || !appVersion || centerUpdate || swellDone.current || prefs.startupSound === false) return
    swellDone.current = true
    const key = 'rone_center_sound_for'
    let heard = ''
    try { heard = localStorage.getItem(key) || '' } catch {}
    if (heard === appVersion) return
    playSwell().then((ok) => { if (ok) { try { localStorage.setItem(key, appVersion) } catch {} } })
  }, [loading, appVersion, centerUpdate, prefs.startupSound])

  // ---- keyboard: Ctrl+R / F5 check for updates (the page itself never reloads) ----
  useEffect(() => {
    const onKey = (e) => {
      if ((e.ctrlKey && e.key.toLowerCase() === 'r') || e.key === 'F5') { e.preventDefault(); refresh() }
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  })

  // ---- dev preview: installs that run (so the queue, the dock and the power-on can be seen) ----
  const devTimer = useRef(null)
  const devInstall = (ids) => {
    setPlugins(prev => prev.map(p => ids.includes(p.id) && !isBusy(p) ? { ...p, status: 'queued', downloadProgress: 0 } : p))
    if (devTimer.current) return
    devTimer.current = setInterval(() => {
      setPlugins(prev => {
        const cur = prev.find(p => p.status === 'downloading') || prev.find(p => p.status === 'queued')
        const inst = prev.find(p => p.status === 'installing')
        if (!cur && !inst) { clearInterval(devTimer.current); devTimer.current = null; return prev }
        return prev.map(p => {
          if (inst && p.id === inst.id) {
            if ((p._ticks || 0) > 8) {
              setTimeout(() => announceInstalled(p, (p.remoteVersion || '').split('.').slice(0, 3).join('.')), 0)
              return { ...p, status: 'up_to_date', installedVersion: p.remoteVersion, _ticks: 0 }
            }
            return { ...p, _ticks: (p._ticks || 0) + 1 }
          }
          if (cur && p.id === cur.id) {
            const prog = Math.min(1, (p.downloadProgress || 0) + 0.07)
            return prog >= 1 && !inst ? { ...p, status: 'installing', downloadProgress: 1 } : { ...p, status: prog >= 1 ? 'ready' : 'downloading', downloadProgress: prog }
          }
          if (!inst && p.status === 'ready' && !cur) return { ...p, status: 'installing' }
          return p
        })
      })
    }, 140)
  }

  // ---- actions ----
  const install = async (id) => {
    if (DEV) { devInstall([id]); return }
    try {
      const r = await api.installPlugin(id)
      if (r && !r.started && r.error) {
        const plugin = pluginsRef.current.find(p => p.id === id)
        const name = plugin ? 'RONE ' + shortName(plugin) : giftRef.current?.id === id ? giftRef.current.name : id
        addToast({ text: installErrorText(r.error, name, t), type: 'error' })
      }
    } catch (e) { addToast({ text: e.message || 'Install failed', type: 'error' }) }
  }
  const updateAll = async () => {
    const ids = updatable(updatesRef.current, access).map(p => p.id)
    if (!ids.length) return
    if (DEV) { devInstall(ids); return }
    for (const id of ids) await install(id)
  }
  const cancel = async (id) => {
    if (DEV) { setPlugins(prev => prev.map(p => p.id === id ? { ...p, status: p.installedVersion ? 'update_available' : 'not_installed', downloadProgress: 0 } : p)); return }
    try { await api.cancelInstall(id) } catch {}
  }
  // Ask the DAW an install waits for to close. It shows its own "save?" question; the install then starts by itself.
  const closeHosts = async (id) => {
    if (DEV) { addToast({ text: 'Asks the program to close.', type: 'info' }); return }
    try {
      const r = await api.closeHosts(id)
      const p = pluginsRef.current.find(x => x.id === id)
      const host = p?.waitingFor?.split(' (')[0] || (p ? 'RONE ' + shortName(p) : '')
      if (r?.blocked) addToast({ text: t('close.blocked', { host }), type: 'info' })
      else if (r?.noWindow && !r.asked) addToast({ text: t('close.noWindow', { host }), type: 'info' })
    } catch {}
  }
  const cancelAll = async () => {
    if (DEV) { setPlugins(prev => prev.map(p => isBusy(p) && p.status !== 'installing' ? { ...p, status: p.installedVersion ? 'update_available' : 'not_installed', downloadProgress: 0 } : p)); return }
    try { await api.cancelInstall('') } catch {}
  }
  const open = async (id) => {
    if (DEV) { addToast({ text: 'Opens the standalone app.', type: 'info' }); return }
    try { const r = await api.openPlugin(id); if (r && !r.success && r.error) addToast({ text: r.error, type: 'error' }) }
    catch (e) { addToast({ text: e.message, type: 'error' }) }
  }
  const openFolder = async (id) => {
    if (DEV) return
    try { const r = await api.openFolder(id); if (r && !r.success && r.error) addToast({ text: r.error, type: 'error' }) } catch (e) { addToast({ text: e.message, type: 'error' }) }
  }
  const buy = (plugin, src = 'card') => {
    // An owner's price opens their signed roneaudio.com/owner link, where checkout applies it (src = where they clicked).
    const link = Object.entries(upsell?.links || {}).find(([id]) => productKey(id) === productKey(plugin.id))?.[1]
    if (link) { openExternal(link + (link.includes('?') ? '&' : '?') + 'src=' + src); return }
    const url = (plugin.store_url || 'https://roneaudio.com/pricing.html')
    openExternal(url + (url.includes('?') ? '&' : '?') + 'utm_source=plugins_center&utm_medium=card')
  }
  // The ALL ACCESS trial for an account that never had a pass (Liran 10.11.2026: an owner had no way to start it).
  // The server hands a signed roneaudio.com/trial link; the page opens the checkout on this account at once.
  const trialLink = upsell?.trial || null
  // Every plugin the gift fits, cheapest first (LibraryView's own tab, there only while the gift runs).
  const showGiftList = () => {
    setGiftShown(false); setQuery(''); setCat('all'); setLibTab('gift'); navigate('library')
    setTimeout(() => document.querySelector('.lib-bar')?.scrollIntoView({ behavior: reduced ? 'auto' : 'smooth' }), 250)
  }
  const tryAll = (src) => { if (trialLink) openExternal(trialLink + (trialLink.includes('?') ? '&' : '?') + 'src=' + src) }
  const manualPdf = async (plugin) => {
    setManualPlugin(null)
    if (DEV) { addToast(t('msg.openingPdf')); return }
    try {
      const r = await api.openManual(plugin.id)
      if (r && !r.success && r.error) addToast({ text: r.error, type: 'error' })
      else if (r?.source === 'video') addToast(t('msg.openingVideo'))
    } catch (e) { addToast({ text: e.message, type: 'error' }) }
  }
  // ---- video guides: the small player here, or YouTube in the browser (prefs.videoMode, Settings) ----
  const watch = (url, title, where) => {
    if (!url) return
    if (videoTarget(url, prefs.videoMode, where) === 'browser') { addToast(t('msg.openingVideo')); openExternal(url); return }
    setVideo(v => ({ url, title: title || '', key: (v?.key || 0) + 1 }))
  }
  setVideoHandler(watch)
  const manualVideo = (plugin) => { setManualPlugin(null); watch(plugin.videoUrl, t('detail.video') + ' · RONE ' + shortName(plugin)) }
  const refresh = async () => {
    if (DEV) { setManifest(m => ({ ...m, syncedAt: Date.now(), offline: false })); addToast(t('msg.checking')); return }
    try { await api.refreshPlugins() } catch (e) { addToast({ text: e.message, type: 'error' }) }
  }
  // Uninstall is held, not clicked (components/Press.jsx HoldButton, on the card and on the plugin's page): the
  // dialog that asked again is gone. Answers { ok, error } when the uninstaller is done, for the key's check or shake.
  const uninstallNow = async (plugin) => {
    const name = 'RONE ' + shortName(plugin)
    const done = t('msg.uninstalled', { name })
    const fail = (error) => { addToast({ text: error, type: 'error' }); return { ok: false, error } }
    if (DEV) {
      const hosts = await pluginHolders(plugin.id)
      if (hosts.length) return fail(`${name} is open in ${hosts.join(', ')}. Close it, then uninstall.`)
      setPlugins(prev => prev.map(p => p.id === plugin.id ? { ...p, status: 'uninstalling' } : p))
      await new Promise(res => setTimeout(res, 1200))
      setPlugins(prev => prev.map(p => p.id === plugin.id ? { ...p, status: 'not_installed', installedVersion: '' } : p))
      addToast({ text: done, type: 'success' })
      return { ok: true }
    }
    try {
      const r = await api.uninstallPlugin(plugin.id)
      if (r?.ok) { addToast({ text: done, type: 'success' }); return { ok: true } }
      return fail(r?.error || t('msg.uninstallFailed', { name }))
    } catch (e) { return fail(e.message) }
  }
  // Which programs hold a plugin's files right now (a DAW with it loaded, its own app): its hold key goes gray and
  // says which one to close (PluginUninstaller.h holdersOf). The dev preview pretends FL Studio holds RONE Flanger.
  const pluginHolders = useCallback(async (id) => {
    if (DEV) return id === 'RoneFlanger' ? ['FL Studio'] : []
    try { const r = await api.pluginHolders(id); return Array.isArray(r?.hosts) ? r.hosts : [] } catch { return [] }
  }, [])

  // ---- account ----
  const afterSignIn = (res, fallback) => {
    if (res?.account) setAccount(res.account)
    if (res?.ok) {
      setLicense(prev => ({ ...prev, licensed: !!res.account?.licensed, customerName: res.account?.name || res.account?.email || prev.customerName }))
      addToast({ text: res.message || fallback, type: 'success' })
      // Audit R071: a first sign-in ended on the Account page with nothing to do
      // there - My Rack shows what the account owns, with Install on each.
      if (viewRef.current === 'account') navigate('rack')
    }
    return res
  }
  // hold(): the Account page's key shows its check before the page moves on (the one button language)
  // code: the 6 digits mailed for a new computer (second try); r.error === 'code_required' asks for them.
  const signIn = async (email, password, hold, code = '') => {
    try {
      const r = DEV ? await devSignIn(email, password, code) : await api.accountSignIn(email, password, code)
      if (r?.ok && hold) await hold()
      return afterSignIn(r, t('msg.signedIn'))
    }
    catch (e) { addToast({ text: e.message, type: 'error' }); return { ok: false, message: e.message } }
  }
  const googleSignIn = async () => {
    try { return afterSignIn(await api.accountGoogleSignIn(), t('msg.signedIn')) }
    catch (e) { return { ok: false, message: e.message } }
  }
  const signOut = async () => {
    try {
      const r = await api.accountSignOut()
      setAccount({ signedIn: false, licensed: false, email: '', name: '', plan: 'none', owned: [], passSource: '', message: '' })
      setLicense(prev => ({ ...prev, licensed: false, customerName: '' }))
      addToast({ text: r?.message || t('msg.signedOut'), type: 'info' })
    } catch (e) { addToast({ text: e.message, type: 'error' }) }
  }
  const activate = async (key) => {
    if (DEV) { await new Promise(res => setTimeout(res, 700)); return { started: false, message: 'That licence key is not valid. Check the e-mail it came in.' } }
    try { return await api.activateLicense(key) } catch (e) { return { success: false, message: e.message } }
  }
  const deactivate = async () => { try { return await api.deactivateLicense() } catch (e) { return { success: false, message: e.message } } }
  const goAccount = (to) => {
    if (to === 'signup') openExternal('https://roneaudio.com/account/signup.html?utm_source=plugins_center&utm_medium=onboarding')
    navigate('account')
  }

  // ---- this account's own prices: the $19 day after a purchase and the owner price (roneaudio.com/api/v1/upsell) ----
  // Asked again whenever what they own changes (a purchase reaches the Center through accountChanged) and when the
  // 24-hour offer runs out. Never for a guest or an ALL ACCESS pass; the server also says nothing to a gift.
  // `gift` tells the server this Center can draw the $20 gift: '1' = is there one, 'seen' = the popup is coming up now.
  const askUpsell = async (mode) => {
    if (!DEV) { try { return await api.getUpsell(mode) } catch { return null } }
    const q = new URLSearchParams(location.search)
    return q.has('upsell') || q.has('gift') ? mockUpsell() : null
  }
  const ownedSig = (account.owned || []).join(',')
  useEffect(() => {
    if (loading) return
    if (!account.signedIn || license.licensed) { setUpsell(null); return }
    let alive = true
    let timer = null
    ;(async () => {
      const r = await askUpsell('1')
      if (!alive) return
      setUpsell(r && r.ok ? r : null)
      const ms = (r?.offer || r?.first) ? Date.parse((r.offer || r.first).endsAt) - Date.now() : 0
      if (ms > 0 && ms < 2 ** 31) timer = setTimeout(() => setUpsellTick(n => n + 1), ms + 3000)
    })()
    return () => { alive = false; if (timer) clearTimeout(timer) }
  }, [loading, account.signedIn, license.licensed, ownedSig, upsellTick])

  // The gift. The page exists only while the window can be seen (Main.cpp syncPage), and the popup waits for a quiet
  // moment, so the 72 hours start when the person really meets it - never in the tray and never under an install.
  const quiet = !loading && !onboardingOpen && !announcement && !upsellShown && !tagged.some(isBusy)
  const giftWaiting = !!upsell?.gift && !upsell.gift.endsAt
  const giftPopped = useRef(false)   // no popup of the site right after it, in the same visit
  useEffect(() => {
    if (!giftWaiting || !quiet) return
    let alive = true
    askUpsell('seen').then(r => { if (alive && r?.ok && r.gift?.endsAt) setUpsell(r) })
    return () => { alive = false }
  }, [giftWaiting, quiet])
  const giftEnds = gift?.endsAt || null
  useEffect(() => {
    if (!giftEnds) { setGiftShown(false); setLibTab(cur => cur === 'gift' ? 'all' : cur); return }
    const timer = setTimeout(() => setUpsellTick(n => n + 1), Date.parse(giftEnds) - Date.now() + 1500)   // over: the ordinary prices
    return () => clearTimeout(timer)
  }, [giftEnds])
  useEffect(() => {
    if (!giftEnds || !quiet || giftShown || giftPopped.current) return
    const key = giftPopupKey({ endsAt: giftEnds })
    try { if (localStorage.getItem(key) === '1' && !DEV) return; localStorage.setItem(key, '1') } catch {}
    giftPopped.current = true
    setGiftShown(true)
  }, [giftEnds, quiet, giftShown])

  // The video popup: once per offer, at an open of the Center after the plugin they bought is installed (it was
  // installed when this window loaded), never over an install or another popup.
  const installedAtStart = useRef(null)
  useEffect(() => { if (!loading && plugins.length && !installedAtStart.current) installedAtStart.current = new Set(plugins.filter(isInstalled).map(p => productKey(p.id))) }, [loading, plugins])
  // The first-plugin offer (an account with nothing of its own yet) pops the same way, at an open of the Center.
  useEffect(() => {
    const live = (x) => (x && Date.parse(x.endsAt) > Date.now() ? x : null)
    const o = live(upsell?.offer) || live(upsell?.first)
    if (!o || loading || onboardingOpen || announcement || upsellShown || !installedAtStart.current) return
    if (tagged.some(isBusy)) return
    if (o.kind !== 'first' && !installedAtStart.current.has(productKey(o.because))) return
    const key = 'rone_center_upsell_seen:' + (o.kind === 'first' ? 'first' : o.because) + ':' + o.endsAt
    let seen = false
    try { seen = localStorage.getItem(key) === '1' } catch {}
    if (seen && !DEV) return
    try { localStorage.setItem(key, '1') } catch {}
    setUpsellShown(o)
  }, [upsell, loading, onboardingOpen, announcement, tagged])
  const upsellPlugin = upsellShown ? tagged.find(p => productKey(p.id) === productKey(upsellShown.product)) : null

  // The banner's personal slide: the $19 plugin while that day runs, else the owner pick.
  const personal = useMemo(() => {
    if (!upsell) return null
    const f = upsell.first && Date.parse(upsell.first.endsAt) > Date.now() ? upsell.first : null
    if (f) {
      const plugin = tagged.find(p => productKey(p.id) === productKey(f.product))
      // a giveaway winner's offer names the plugin they won (site 4a9e389): "Because you have RONE Sidechain"
      return plugin && !plugin.owned ? { plugin, kind: 'first', becauseName: f.becauseName || '', line: f.line || '', endsAt: f.endsAt } : null
    }
    const o = upsell.offer && Date.parse(upsell.offer.endsAt) > Date.now() ? upsell.offer : null
    const id = o ? o.product : upsell.owner?.pick
    const plugin = id && tagged.find(p => productKey(p.id) === productKey(id))
    if (!plugin || plugin.owned) return null
    return { plugin, becauseName: (o ? o.becauseName : upsell.owner?.becauseName) || '', line: o?.line || '' }
  }, [upsell, tagged])

  // ---- the deals list (roneaudio.com/api/v1/optin; Liran's sales plan 14.10, Black Friday early access) ----
  // A switch in Settings for every signed-in account, and ONE banner ask - never to a gift pass.
  const [optin, setOptin] = useState(null)
  // The friend link of a signed-in customer (26.12.2026). null = nothing is drawn.
  const [friend, setFriend] = useState(null)
  useEffect(() => {
    setFriend(null)
    if (loading || !account.signedIn) return
    if (DEV) { setFriend(mockFriend()); return }
    let alive = true
    api.getFriend().then(r => { if (alive && r?.ok) setFriend(r) }).catch(() => {})
    return () => { alive = false }
  }, [loading, account.signedIn])
  useEffect(() => {
    if (loading || !account.signedIn) { setOptin(null); return }
    if (DEV) { setOptin({ on: new URLSearchParams(location.search).get('optin') === '1' }); return }
    let alive = true
    api.getOptin().then(r => { if (alive) setOptin(r && typeof r.on === 'boolean' ? { on: r.on } : null) }).catch(() => {})
    return () => { alive = false }
  }, [loading, account.signedIn])
  const changeOptin = async (on) => {
    setOptin({ on })
    if (DEV) { addToast({ text: t(on ? 'msg.optinOn' : 'msg.optinOff'), type: 'success' }); return }
    let r = null
    try { r = await api.setOptin(on) } catch {}
    if (r && typeof r.on === 'boolean') { setOptin({ on: r.on }); addToast({ text: t(r.on ? 'msg.optinOn' : 'msg.optinOff'), type: 'success' }) }
    else { setOptin({ on: !on }); addToast({ text: t('msg.optinFail'), type: 'error' }) }
  }
  const [optinAsked, setOptinAsked] = useState(() => { try { return localStorage.getItem('rone_center_optin_asked') === '1' } catch { return false } })
  const answerOptin = (yes) => {
    try { localStorage.setItem('rone_center_optin_asked', '1') } catch {}
    setOptinAsked(true)
    if (yes) changeOptin(true)
  }
  const optinAsk = optin && !optin.on && !optinAsked && account.passSource !== 'comp' ? answerOptin : null

  // ---- the site's feed: popups and the banner's console slides in ONE answer (/api/v1/popup?surface=center) ----
  const feedP = useRef(null)
  const loadFeed = (fresh) => {
    if (fresh || !feedP.current) feedP.current = api.getAnnouncements().catch(() => null)
    return feedP.current
  }
  // The banner's console slides (roneaudio.com/admin#banners, 22.11.2026), for everyone - signed in or not. A Center
  // left open for days asks again when its window comes back after 3 hours, so a banner that ended goes away.
  const [banners, setBanners] = useState([])
  useEffect(() => {
    if (loading) return
    if (DEV) { setBanners(new URLSearchParams(location.search).has('nobanners') ? [] : mockBanners); return }
    let alive = true
    let last = 0
    const pull = (fresh) => {
      last = Date.now()
      loadFeed(fresh).then(f => { if (alive && f && f.ok !== false) setBanners(Array.isArray(f.banners) ? f.banners : []) })
    }
    pull(false)
    const onFocus = () => { if (Date.now() - last > 3 * 3600000) pull(true) }
    window.addEventListener('focus', onFocus)
    return () => { alive = false; window.removeEventListener('focus', onFocus) }
  }, [loading])

  // ---- announcements (the website's popups), once per page after the catalog is in ----
  const announceAsked = useRef(false)
  const latest = useRef({})
  latest.current = { plugins: tagged, ownedKeys, licensed: license.licensed, passSource: account.passSource }
  useEffect(() => {
    if (loading || announceAsked.current || !plugins.length || onboardingOpen || upsellShown || giftPopped.current) return
    if (!(account.signedIn || license.licensed)) return
    announceAsked.current = true
    setTimeout(async () => {
      let feed = null
      if (DEV) feed = new URLSearchParams(location.search).has('announce') ? mockAnnouncements : null
      else { try { feed = await loadFeed(false) } catch {} }
      if (!feed?.popups?.length || giftPopped.current) return
      const item = pickAnnouncement(feed.popups, { ...latest.current, ignoreMemory: DEV, t })
      if (!item) return
      if (!DEV) rememberAnnouncement(item.popup.id)
      setAnnouncement(item)
    }, 1800)
  }, [loading, plugins.length, account.signedIn, license.licensed, onboardingOpen, upsellShown])
  const runAnnouncement = () => {
    const item = announcement
    setAnnouncement(null)
    if (!item) return
    if (item.primary.kind === 'install') install(item.plugin.id)
    else if (item.primary.url) callNative('openExternalUrl', item.primary.url).catch(() => {})
  }

  const handlers = {
    onInstall: install, onCancel: cancel, onCloseHosts: closeHosts, onOpen: open, onDetail: openDetail, onBuy: buy, onTryAll: trialLink ? () => tryAll('hero') : null,
    onSignIn: () => navigate('account'), onManual: setManualPlugin, onOpenFolder: openFolder, onUninstall: uninstallNow,
    onHolders: pluginHolders,
  }
  const detailPlugin = tagged.find(p => p.id === detailId)
  const installedCount = tagged.filter(isInstalled).length

  return (
    <div className="h-screen flex flex-col bg-rone-bg overflow-hidden">
      {centerApplying > 0 && <CenterApplying t={t} since={centerApplying} step={centerStep} />}
      {centerUpdate && !centerApplying && (
        <div className="flex-shrink-0 flex items-center gap-3 px-6 min-h-[48px] border-b border-[#1C1E23] bg-[#15171B]">
          <span className="led led-upd" />
          <span className="text-[13px] font-semibold text-rone-text-secondary">{t('cu.ready', { version: centerUpdate.split('.').slice(0, 3).join('.') })}</span>
          <span className="flex-1" />
          <button className="btn btn-pri btn-sm" onClick={() => api.applyCenterUpdate().catch(() => {})}>{t('cu.restart')}</button>
        </div>
      )}

      <div className="flex-1 min-h-0 flex">
        <Sidebar t={t} view={view} onNavigate={navigate} updatesCount={ups.length} account={account} license={license}
                 ownedPlugins={ownedPlugins} locale={locale} giftApp={giftApp} onInstall={install} onOpen={open}
                 onTryAll={trialLink ? () => tryAll('sidebar') : null} version={appVersion.split('.').slice(0, 3).join('.')} />

        <main className="flex-1 min-w-0 flex flex-col relative">
          <TopBar gift={gift} onGift={() => setGiftShown(true)} t={t} searchQuery={query} onSearchChange={(q) => { if (q && !query) setLibTab('all'); setQuery(q); if (q && view !== 'library') navigate('library') }}
                  onRefresh={refresh} manifest={manifest} account={account} license={license} daws={daws} dawId={dawId}
                  onPickDaw={() => navigate('settings')} onAccount={() => navigate('account')} />

          {manifest.offline && (
            <div className="flex-shrink-0 flex items-center gap-3 px-6 min-h-[48px] border-b border-[#1C1E23] bg-[#15171B] text-[13px] text-rone-text-secondary" role="status">
              <span className="led led-upd" />{t('offline.banner')}
              <span className="flex-1" />
              <button className="btn btn-ghost btn-sm" onClick={refresh}>{t('offline.retry')}</button>
            </div>
          )}

          <div ref={scroller} className="page flex-1 min-h-0 overflow-y-auto scroll-y">
            {view === 'library' && (
              <LibraryView gift={gift} onGift={showGiftList} t={t} plugins={tagged} loading={loading} access={access} account={account} license={license} personal={personal} optinAsk={optinAsk}
                           tips={localTips} reduced={reduced} query={query} setQuery={setQuery} cat={cat} setCat={setCat} sort={sort} setSort={setSort}
                           tab={libTab} setTab={setLibTab} view={prefs.libView} setView={(v) => setPrefs({ libView: v })}
                           catLabel={catLabel} onNavigate={navigate} onUpdateAll={updateAll} onRefresh={refresh} handlers={handlers} vstmApp={vstmApp} ups={ups}
                           banners={banners} optinOn={!!optin?.on} onOptin={account.signedIn ? changeOptin : () => navigate('account')} />
            )}
            {view === 'updates' && (
              <UpdatesView t={t} plugins={updatesPool} access={access} onInstall={install} onUpdateAll={updateAll} onCancel={cancel} onCloseHosts={closeHosts} onRefresh={refresh} onDetail={openDetail} />
            )}
            {view === 'detail' && detailPlugin && (
              <DetailView t={t} plugin={detailPlugin} access={access} reduced={reduced} daws={daws} dawId={dawId} videoMode={prefs.videoMode} lang={prefs.lang}
                          onDaw={(id) => setPrefs({ daw: id })} catLabel={catLabel} onBack={closeDetail}
                          onInstall={install} onCancel={cancel} onCloseHosts={closeHosts} onOpen={open} onBuy={(p) => buy(p, 'detail')} onSignIn={() => navigate('account')}
                          onTryAll={trialLink ? () => tryAll('detail') : null} signedIn={!!account.signedIn}
                          onManualPdf={manualPdf} onOpenFolder={openFolder} onUninstall={uninstallNow} onHolders={pluginHolders} />
            )}
            {view === 'rack' && <RackView t={t} plugins={tagged} access={access} onDetail={openDetail} onTryAll={trialLink ? () => tryAll('rack') : null} />}
            {view === 'learn' && <LearnView t={t} plugins={tagged} tips={localTips} videoMode={prefs.videoMode} catLabel={catLabel} onManualPdf={manualPdf} onDetail={openDetail} />}
            {view === 'support' && (
              <SupportView t={t} plugins={tagged} account={account} platform={platform} appVersion={appVersion} onNavigate={navigate} />
            )}
            {view === 'settings' && (
              <SettingsView t={t} prefs={prefs} setPrefs={setPrefs} daws={daws} platform={platform} manifest={manifest} optin={optin} onOptin={changeOptin}
                            onRefresh={refresh} onShowOnboarding={() => setOnboardingOpen(true)} addToast={addToast} />
            )}
            {view === 'account' && (
              <AccountView t={t} locale={locale} plugins={tagged} access={access} onTryAll={trialLink ? () => tryAll('account') : null} license={license} account={account} onSignIn={signIn} onSignOut={signOut}
                           onGoogleSignIn={googleSignIn} onGoogleCancel={() => api.accountGoogleCancel().catch(() => {})}
                           onActivate={activate} onDeactivate={deactivate} installedCount={installedCount} ownedPlugins={ownedPlugins}
                           onOpenDetail={openDetail} friend={friend} />
            )}
          </div>

          <InstallDock t={t} plugins={tagged} platform={platform} onCancelAll={cancelAll} onCloseHosts={closeHosts} />
        </main>
      </div>

      <ManualDialog t={t} plugin={manualPlugin} onPdf={manualPdf} onVideo={manualVideo} onClose={() => setManualPlugin(null)} />

      <VideoPlayer t={t} video={video} lifted={tagged.some(p => ['installing', 'downloading', 'waiting', 'ready', 'queued'].includes(p.status))}
                   onBrowser={(url) => { setVideo(null); openExternal(url) }} onClose={closeVideo} />

      {giftShown && gift && !onboardingOpen && !announcement && (
        <GiftModal t={t} gift={gift} plugins={tagged} reduced={reduced} onAll={showGiftList} onClose={() => setGiftShown(false)}
                   onBuy={(p) => { setGiftShown(false); buy(p, 'popup') }} />
      )}

      {upsellShown && !onboardingOpen && (
        <UpsellModal t={t} offer={upsellShown} plugin={upsellPlugin} accent={upsellPlugin ? accentOf(upsellPlugin) : '#E8EAED'} reduced={reduced}
                     onBuy={() => { const p = upsellPlugin; setUpsellShown(null); if (p) buy(p, 'popup') }} onClose={() => setUpsellShown(null)} />
      )}

      {announcement && !onboardingOpen && (
        <AnnouncementModal t={t} item={announcement} onPrimary={runAnnouncement} onClose={() => setAnnouncement(null)} />
      )}

      <Onboarding t={t} open={onboardingOpen} prefs={prefs} setPrefs={setPrefs} daws={daws} platform={platform}
                  freePlugin={tagged.find(p => p.free)} signedIn={!!account.signedIn}
                  onInstallFree={() => { const f = tagged.find(p => p.free); if (f) install(f.id) }}
                  onAccount={goAccount} onClose={() => setOnboardingOpen(false)} />

      <Toasts toasts={toasts} onRemove={removeToast} />
    </div>
  )
}
