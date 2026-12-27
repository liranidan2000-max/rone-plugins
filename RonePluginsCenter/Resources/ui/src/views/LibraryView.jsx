import React from 'react'
import Hero from '../components/Hero'
import PluginCard from '../components/PluginCard'
import { Seg } from '../components/ui'
import { CATEGORY_KEYS, categoriesOf, isBusy, isInstalled, isNew, matchesSearch, priceOf, sortPlugins, updatable } from '../catalog'

function Skeleton () {
  return (
    <div className="flex flex-col" aria-hidden="true">
      <div className="skeleton h-[196px] rounded-[12px]" />
      <div className="skeleton h-4 w-2/5 rounded mt-4" /><div className="skeleton h-3 w-11/12 rounded mt-3" /><div className="skeleton h-3 w-3/5 rounded mt-2" />
    </div>
  )
}

// The tabs of the library: where every plugin stands for this person.
const TABS = [
  ['gift', (p) => priceOf(p)?.kind === 'gift'],
  ['all', () => true],
  ['updates', (p, ups) => ups.has(p.id) || (isBusy(p) && !!p.installedVersion)],
  ['new', (p) => isNew(p)],
  ['installed', (p) => isInstalled(p) || (isBusy(p) && !!p.installedVersion)],
  ['not', (p) => !isInstalled(p) && !(isBusy(p) && !!p.installedVersion)],
]

export default function LibraryView ({ t, plugins, loading, access, account, license, personal, optinAsk, tips, reduced, query, setQuery,
                                       cat, setCat, sort, setSort, tab, setTab, view, setView, catLabel, onNavigate, onUpdateAll, onRefresh, handlers,
                                       gift, onGift, vstmApp, ups: allUps, banners, optinOn, onOptin }) {
  const ups = allUps || updatable(plugins, access)   // App's list carries RONE VST MANAGER's update too
  const upIds = new Set(ups.map(p => p.id))
  const base = plugins.filter(p => (cat === 'all' || categoriesOf(p).includes(cat)) && matchesSearch(p, query, catLabel))
  const inTab = (TABS.find(([id]) => id === tab) || TABS[1])[1]
  const sorted = sortPlugins(base.filter(p => inTab(p, upIds)), access, sort)
  const shown = tab === 'gift' ? [...sorted].sort((a, b) => priceOf(a).live - priceOf(b).live) : sorted
  const list = view === 'list'
  const empty = !loading && plugins.length > 0 && shown.length === 0 && !(tab === 'updates' && ups.length > 0)   // (only RONE VST MANAGER has an update)

  return (
    <div className="flex flex-col">
      {!query && (
        <div className="mb-[34px]">
          <Hero gift={gift} onGift={onGift} t={t} plugins={plugins} app={vstmApp} access={access} account={account} license={license} personal={personal} optinAsk={optinAsk} onBuy={handlers.onBuy} onTryAll={handlers.onTryAll} tips={tips} reduced={reduced}
                onInstall={handlers.onInstall} onDetail={handlers.onDetail} onAccount={() => onNavigate('account')}
                banners={banners} ups={ups} onUpdateAll={onUpdateAll} onNavigate={onNavigate} onManual={handlers.onManual} onOptin={onOptin} optinOn={optinOn} />
        </div>
      )}

      <div className="lib-bar mb-7">
        <div className="lib-tabs" role="tablist" aria-label={t('nav.library')}>
          {TABS.filter(([id]) => id !== 'gift' || gift).map(([id, test]) => {
            const n = base.filter(p => test(p, upIds)).length
            return (
              <button key={id} role="tab" aria-selected={tab === id} onClick={() => setTab(id)} className={`tab mr-7 mt-2 ${tab === id ? 'on' : ''}`}>
                {t('lib.tab.' + id)}<b className={id === 'updates' && n ? 'hot' : ''}>{n}</b>
              </button>
            )
          })}
        </div>
        <div className="lib-tools">
          <select value={cat} onChange={(e) => setCat(e.target.value)} aria-label={t('lib.category')} className="field field-sm">
            {['all', ...CATEGORY_KEYS].map(c => <option key={c} value={c}>{c === 'all' ? t('lib.everyKind') : catLabel(c)}</option>)}
          </select>
          <select value={sort} onChange={(e) => setSort(e.target.value)} aria-label={t('lib.sort')} className="field field-sm">
            <option value="yours">{t('lib.sortYours')}</option>
            <option value="new">{t('lib.sortNew')}</option>
            <option value="name">{t('lib.sortName')}</option>
          </select>
          <Seg label={t('lib.view')} value={list ? 'list' : 'grid'} onChange={setView} options={[['grid', t('lib.grid')], ['list', t('lib.list')]]} />
        </div>
      </div>

      {/* The updates in one press, where the updates are (the sidebar counts them, the banner says what is new) */}
      {tab === 'updates' && ups.length > 0 && (
        <div className="flex items-center gap-3 mb-7">
          <span className="led led-upd" />
          <span className="flex-1 min-w-0 text-[14px] text-rone-text-secondary">{ups.length === 1 ? t('upd.one') : t('upd.many', { n: ups.length })}</span>
          <button className="btn btn-ghost btn-sm" onClick={() => onNavigate('updates')}>{t('upd.details')}</button>
          <button className="btn btn-pri btn-sm" onClick={onUpdateAll}>{t('updates.all', { n: ups.length })}</button>
        </div>
      )}

      {loading && plugins.length === 0 ? (
        <div className="lib-grid">{[...Array(6)].map((_, i) => <Skeleton key={i} />)}</div>
      ) : shown.length > 0 && (
        <div key={(list ? 'l' : 'g') + tab} className={list ? 'panel fx-stagger px-[22px] py-1.5' : 'lib-grid fx-stagger'}>
          {shown.map(p => <PluginCard key={p.id} t={t} plugin={p} access={access} catLabel={catLabel} list={list} {...handlers} />)}
        </div>
      )}

      {empty && (
        <div className="panel-in p-12 text-center text-[14px]">
          {query ? t('lib.noResults', { q: query }) : tab === 'updates' ? t('updates.none') : t('lib.nothingHere')}
          {(query || cat !== 'all' || tab !== 'all') && (
            <div className="mt-4"><button className="btn btn-out btn-sm" onClick={() => { setQuery(''); setCat('all'); setTab('all') }}>{t('lib.showAll')}</button></div>
          )}
        </div>
      )}
      {!loading && plugins.length === 0 && (
        <div className="panel-in p-12 text-center text-[14px]">
          {t('lib.empty')}
          <div className="mt-4"><button className="btn btn-out btn-sm" onClick={onRefresh}>{t('lib.retry')}</button></div>
        </div>
      )}
    </div>
  )
}
