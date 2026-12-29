// A product whose name is not public yet stands in this (public) repository only under a hash of its id:
// "x" + FNV-1a (32 bit) of the id in small letters. The same as Source/UnnamedProduct.h; see there for when it goes.
export function nameKey (id) {
  let h = 0x811c9dc5
  for (const c of String(id || '').toLowerCase()) h = Math.imul(h ^ (c.charCodeAt(0) & 255), 0x01000193) >>> 0
  return 'x' + h.toString(16).padStart(8, '0')
}
