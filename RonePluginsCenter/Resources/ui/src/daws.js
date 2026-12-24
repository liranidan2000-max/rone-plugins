// Every DAW the Center has steps for. The ones found on this computer come
// first, under the name they were found with; the rest are always there too: a
// DAW the Center did not find (its own folder, another disk) can still be chosen
// (support 46A70349: only REAPER was found, so only REAPER could be picked).
const ALL = [
  ['fl', 'FL Studio'], ['ableton', 'Ableton Live'], ['cubase', 'Cubase'], ['studioone', 'Studio One'],
  ['reaper', 'REAPER'], ['bitwig', 'Bitwig Studio'], ['protools', 'Pro Tools'], ['logic', 'Logic Pro'],
]

export function dawList (daws = [], platform = 'mac') {
  const found = daws.map(d => d.id)
  const rest = ALL.filter(([id]) => !found.includes(id) && (id !== 'logic' || platform === 'mac'))
  return [...daws.map(d => [d.id, d.name]), ...rest]
}

// The chosen DAW ({ id, name, icon? }), found on this computer or not; else the first one found.
export function dawOf (daws = [], dawId = null) {
  const known = ALL.find(([id]) => id === dawId)
  return daws.find(d => d.id === dawId) || (known ? { id: known[0], name: known[1] } : daws[0] || null)
}

// The short strip on a plugin's page: what was found (or three common ones),
// and always the one that was chosen.
export function dawStrip (daws = [], dawId = null) {
  const base = daws.length ? daws.map(d => [d.id, d.name]) : ALL.slice(0, 3)
  const chosen = dawId && !base.some(([id]) => id === dawId) && ALL.find(([id]) => id === dawId)
  return chosen ? [...base, chosen] : base
}
