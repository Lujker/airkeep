// Offline decision table. No network, plug-in loader, executable content or persistence.
// The caller supplies already authenticated metadata. An actual implementation
// would require a separately maintained, pinned metadata client before this layer.
'use strict'
const { createHash } = require('node:crypto')
const { TextDecoder } = require('node:util')
const den = reason => ({ state:'blocked', reason })
const checkId = id => typeof id === 'string' && /^[a-z][a-z0-9-]{0,40}$/.test(id)
const integer = n => Number.isSafeInteger(n) && n > 0
const exact = (obj,keys) => obj && typeof obj === 'object' && !Array.isArray(obj) &&
  Object.keys(obj).sort().join('|') === keys.split(' ').sort().join('|')
const fingerprint = bytes => createHash('sha256').update(bytes).digest('hex')

function evaluate(trust, release, contents, now) {
  // Everything in trust is local. No bytes in the manifest can grant a privilege.
  if (!trust || !release || !integer(now) || !trust.online) return den('offline')
  if (!trust.verified || release.catalog !== trust.catalog || !trust.publishers?.includes(release.publisher) ||
      !checkId(release.publisher) || !checkId(release.id)) return den('origin')
  if (!integer(release.expires) || now >= release.expires || now < trust.lastChecked) return den('expired')
  if (!integer(release.sequence) || release.sequence < trust.lastSequence ||
      !integer(release.revision)) return den('older')
  const id = release.publisher+'/'+release.id
  if (trust.revoked.includes(id) || trust.revoked.includes(release.sha) ||
      trust.revoked.includes(release.publisher)) return den('revoked')
  const prior = trust.installed[id]
  if (prior && (release.revision < prior.revision ||
      release.revision === prior.revision && prior.sha !== release.sha)) return den('older')
  if (!Buffer.isBuffer(contents) || contents.length > 16384 || contents.length !== release.bytes ||
      fingerprint(contents) !== release.sha) return den('integrity')

  let manifest
  try { manifest = JSON.parse(new TextDecoder('utf-8',{fatal:true}).decode(contents)) }
  catch { return den('schema') }
  // Educational subset of the existing watch draft. No commands, paths,
  // URLs, webhooks, shell snippets, arbitrary source strings or embedded HTML.
  if (!exact(manifest,'kind schema belowMiB time') || manifest.schema !== 1 ||
      manifest.kind !== 'system-space' || !integer(manifest.belowMiB) ||
      manifest.belowMiB < 1024 || manifest.belowMiB > 1048576 ||
      typeof manifest.time !== 'string' || !/^(?:[01]\d|2[0-3]):[0-5]\d$/.test(manifest.time))
    return den('schema')
  if (trust.approved[id] !== release.sha) return {state:'review', id, needs:['free-space','local-notification']}
  return {state:'draft',id,enabled:false,belowMiB:manifest.belowMiB,time:manifest.time}
}
module.exports = {evaluate,fingerprint}
