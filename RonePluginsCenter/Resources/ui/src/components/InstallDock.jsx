import React from 'react'
import { Icon } from './ui'
import Plate from './Plate'
import { closeLabel, shortName } from '../catalog'

// One queue for everything in flight, at the bottom of the page: what runs now,
// what follows, the promise of one permission prompt for the batch, and Cancel.
const ORDER = { installing: 0, downloading: 1, waiting: 2, ready: 3, queued: 4 }

export default function InstallDock ({ t, plugins, platform, onCancelAll, onCloseHosts }) {
  const active = plugins.filter(p => ORDER[p.status] !== undefined)
                        .sort((a, b) => ORDER[a.status] - ORDER[b.status])
  if (!active.length) return null

  const head = active[0]
  const rest = active.slice(1)
  const name = 'RONE ' + shortName(head)
  const line = head.status === 'installing' ? t('dock.installing', { name })
             : head.status === 'downloading' ? t('dock.downloading', { name })
             : head.status === 'waiting' ? t('dock.waiting', { name, host: head.waitingFor || name })
             : head.status === 'ready' ? t('dock.ready', { name })
             : t('dock.queued', { name })
  const pct = head.status === 'downloading' ? Math.round((head.downloadProgress || 0) * 100) : null
  const cancellable = active.some(p => p.status !== 'installing')

  return (
    <div role="status" aria-live="polite"
         className="fx-toast panel absolute left-[26px] right-[26px] min-[1121px]:left-10 min-[1121px]:right-10 bottom-4 z-20 flex items-center gap-4 pl-4 pr-3.5 py-3">
      <Plate plugin={head} size={36} />
      <div className="flex-1 min-w-0">
        <div className="flex items-center gap-2 text-[13.5px] font-semibold min-w-0">
          <span className="truncate text-white">{line}</span>
          {rest.length > 0 && (
            <span className="text-rone-text-dim truncate">
              {t('dock.next', { names: rest.map(p => shortName(p)).join(', ') })}
            </span>
          )}
          {pct !== null && <span className="ml-auto readout readout-sm">{pct}%</span>}
        </div>
        <div className={`prog mt-2.5 ${pct === null ? 'indet' : ''}`} aria-hidden="true"><i style={{ width: `${pct || 0}%` }} /></div>
      </div>
      <span className="hidden min-[1240px]:flex items-center gap-2 text-[12px] text-rone-text-dim whitespace-nowrap">
        <Icon.shield className="w-3.5 h-3.5" />{platform === 'mac' ? t('dock.shieldMac') : t('dock.shieldWin')}
      </span>
      {head.status === 'waiting' && (
        <button className="btn btn-pri btn-sm whitespace-nowrap" onClick={() => onCloseHosts(head.id)}>{closeLabel(head.waitingFor, t)}</button>
      )}
      {cancellable && <button className="btn btn-ghost btn-sm" onClick={onCancelAll}>{t('dock.cancel')}</button>}
    </div>
  )
}
