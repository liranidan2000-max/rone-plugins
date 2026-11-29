import { test } from 'node:test'
import assert from 'node:assert/strict'
import { youtubeId, youtubeStart, playerUrl, watchUrl, videoTarget } from '../src/video.js'

test('youtubeId: every link shape we hand out', () => {
  assert.equal(youtubeId('https://www.youtube.com/watch?v=gNoltmk77DM'), 'gNoltmk77DM')
  assert.equal(youtubeId('https://youtu.be/5O7U35jwAzI'), '5O7U35jwAzI')
  assert.equal(youtubeId('https://youtu.be/5O7U35jwAzI?t=30'), '5O7U35jwAzI')
  assert.equal(youtubeId('https://m.youtube.com/watch?v=-r0vWiVWTL4&list=x'), '-r0vWiVWTL4')
  assert.equal(youtubeId('https://www.youtube.com/shorts/lbKXq6iuctM'), 'lbKXq6iuctM')
  assert.equal(youtubeId('https://www.youtube.com/embed/htrhBnLIBtQ'), 'htrhBnLIBtQ')
})

test('youtubeId: not a video = empty (goes to the browser)', () => {
  assert.equal(youtubeId('https://roneaudio.com/guides/'), '')
  assert.equal(youtubeId('https://www.youtube.com/@roneplugins'), '')
  assert.equal(youtubeId('https://youtu.be/short'), '')
  assert.equal(youtubeId('https://evil.com/watch?v=gNoltmk77DM'), '')
  assert.equal(youtubeId(''), '')
  assert.equal(youtubeId(null), '')
})

test('youtubeStart: seconds and 1m30s', () => {
  assert.equal(youtubeStart('https://youtu.be/5O7U35jwAzI?t=90'), 90)
  assert.equal(youtubeStart('https://www.youtube.com/watch?v=gNoltmk77DM&t=1m30s'), 90)
  assert.equal(youtubeStart('https://youtu.be/5O7U35jwAzI'), 0)
})

test('playerUrl / watchUrl', () => {
  assert.equal(playerUrl('gNoltmk77DM', 90), 'https://roneaudio.com/center/player?v=gNoltmk77DM&start=90')
  assert.equal(playerUrl('gNoltmk77DM'), 'https://roneaudio.com/center/player?v=gNoltmk77DM')
  assert.equal(playerUrl('gNoltmk77DM', 0, 'http://localhost:8824/center/player.html'), 'http://localhost:8824/center/player.html?v=gNoltmk77DM')
  assert.equal(watchUrl('gNoltmk77DM', 42.7), 'https://www.youtube.com/watch?v=gNoltmk77DM&t=42s')
  assert.equal(watchUrl('gNoltmk77DM', 0), 'https://www.youtube.com/watch?v=gNoltmk77DM')
})

test('videoTarget: the setting, the one-click other way, non-YouTube links', () => {
  const yt = 'https://youtu.be/5O7U35jwAzI'
  assert.equal(videoTarget(yt, 'center'), 'center')
  assert.equal(videoTarget(yt, undefined), 'center')
  assert.equal(videoTarget(yt, 'browser'), 'browser')
  assert.equal(videoTarget(yt, 'center', 'browser'), 'browser')
  assert.equal(videoTarget(yt, 'browser', 'center'), 'center')
  assert.equal(videoTarget('https://roneaudio.com/', 'center'), 'browser')
})
