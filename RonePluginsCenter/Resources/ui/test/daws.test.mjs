import test from 'node:test'
import assert from 'node:assert/strict'
import { dawList, dawOf, dawStrip } from '../src/daws.js'

const reaper = [{ id: 'reaper', name: 'REAPER' }]

test('one DAW found: it is first and every other one can still be chosen', () => {
  const ids = dawList(reaper, 'mac').map(([id]) => id)
  assert.equal(ids[0], 'reaper')
  assert.deepEqual([...ids].sort(), ['ableton', 'bitwig', 'cubase', 'fl', 'logic', 'protools', 'reaper', 'studioone'])
})

test('a found DAW keeps the name it was found with', () => {
  assert.deepEqual(dawList([{ id: 'fl', name: 'FL Studio 2026' }], 'windows')[0], ['fl', 'FL Studio 2026'])
})

test('Logic Pro is a Mac program', () => {
  assert.ok(!dawList([], 'windows').some(([id]) => id === 'logic'))
  assert.ok(dawList([], 'mac').some(([id]) => id === 'logic'))
})

test('the strip on a plugin page always holds the chosen DAW', () => {
  assert.deepEqual(dawStrip(reaper, 'logic').map(([id]) => id), ['reaper', 'logic'])
  assert.deepEqual(dawStrip(reaper, 'reaper').map(([id]) => id), ['reaper'])
  assert.equal(dawStrip([], null).length, 3)
})

test('the name shown is the chosen DAW, found or not', () => {
  assert.equal(dawOf(reaper, 'logic').name, 'Logic Pro')
  assert.equal(dawOf(reaper, 'reaper').name, 'REAPER')
  assert.equal(dawOf(reaper, null).name, 'REAPER')
  assert.equal(dawOf([], null), null)
})
