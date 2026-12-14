import { Tox } from 'js-toxcore-c'

function hex(bytes: Uint8Array): string {
  return Array.from(bytes, (byte) => byte.toString(16).padStart(2, '0')).join('').toUpperCase()
}

/** A new Tox's address, or the error that stopped it. */
export function toxAddress(): string {
  try {
    const tox = new Tox({ udpEnabled: false, localDiscoveryEnabled: false })
    try {
      return hex(tox.address)
    } finally {
      tox[Symbol.dispose]()
    }
  } catch (error) {
    return `error: ${error instanceof Error ? `${error.name}: ${error.message}` : String(error)}`
  }
}
