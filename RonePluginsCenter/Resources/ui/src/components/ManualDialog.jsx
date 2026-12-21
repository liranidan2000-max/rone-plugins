import React from 'react'
import { Dialog, Icon } from './ui'
import Plate from './Plate'
import { shortName } from '../catalog'

// MANUAL: the PDF or the YouTube guide.
export default function ManualDialog ({ t, plugin, onPdf, onVideo, onClose }) {
  if (!plugin) return null
  const title = t('manual.title', { name: 'RONE ' + shortName(plugin) })
  const Choice = ({ icon: I, title, sub, onClick, enabled }) => (
    <button onClick={onClick} disabled={!enabled} className="door flex items-center w-full disabled:opacity-45">
      <I className="w-5 h-5 flex-none mr-4" />
      <span className="min-w-0"><b className="block text-[14px] font-bold text-white">{title}</b><span className="block mt-0.5 text-[12.5px] text-rone-text-dim">{sub}</span></span>
    </button>
  )
  return (
    <Dialog open={!!plugin} onClose={onClose} label={title} width={420}>
      <div className="flex items-center gap-3.5 mb-5">
        <Plate plugin={plugin} size={44} />
        <h2 className="m-0 flex-1 ttl text-[17px] leading-[1.2] text-white">{title}</h2>
        <button onClick={onClose} aria-label={t('dlg.close')} className="key-i"><Icon.close className="w-4 h-4" /></button>
      </div>
      <div className="flex flex-col gap-2.5">
        <Choice icon={Icon.pdf} title={t('manual.pdf')} sub={t('manual.pdfSub')} enabled={!!plugin.hasManual} onClick={() => onPdf(plugin)} />
        <Choice icon={Icon.learn} title={t('manual.video')} sub={plugin.videoUrl ? t('manual.videoSub') : t('manual.videoNone')}
                enabled={!!plugin.videoUrl} onClick={() => onVideo(plugin)} />
      </div>
    </Dialog>
  )
}
