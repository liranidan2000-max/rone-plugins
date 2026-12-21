import React from 'react'
import { Icon } from './ui'

// Messages, read out by screen readers (role="status" / "alert"). An install
// that finished says where to find the plugin in the user's DAW.
const TONE = { success: '#3EE08B', error: '#FF5A6E', info: '#E8EAED' }

export default function Toasts ({ toasts, onRemove }) {
  return (
    <div className="fixed right-5 top-[80px] z-[80] flex flex-col gap-2 w-[360px] max-w-[calc(100vw-40px)] pointer-events-none">
      {toasts.map(x => (
        <div key={x.id} role={x.type === 'error' ? 'alert' : 'status'}
             className="fx-toast pointer-events-auto panel px-4 py-3.5">
          <div className="flex items-start gap-3">
            <span className="led on fx-led mt-[7px]" style={{ '--l': x.accent || TONE[x.type] || TONE.info }} />
            <div className="flex-1 min-w-0">
              {x.title && <p className="m-0 ttl text-[14.5px] text-white">{x.title}</p>}
              <p className={`m-0 ${x.title ? 'text-[12.5px] text-rone-text-dim mt-1' : 'text-[13.5px] leading-[1.45] text-rone-text-primary'} whitespace-pre-line`}>{x.text}</p>
              {x.steps && (
                <ol className="mt-2.5 mb-0.5 p-0 list-none text-[12.5px] leading-[1.45] text-rone-text-secondary flex flex-col gap-2">
                  {x.steps.map((s, i) => <li key={i} className="flex"><span className="readout readout-sm self-start mr-2.5">{i + 1}</span><span className="min-w-0">{s}</span></li>)}
                </ol>
              )}
            </div>
            <button onClick={() => onRemove(x.id)} aria-label="Close" className="key-i -mr-1.5 -mt-1 w-[26px] h-[26px]">
              <Icon.close className="w-3.5 h-3.5" />
            </button>
          </div>
        </div>
      ))}
    </div>
  )
}
