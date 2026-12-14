import { resolve } from 'node:path'

/** Whether `child` is `parent` or inside it. */
export function isInsidePath(child: string, parent: string): boolean {
  const c = resolve(child)
  const p = resolve(parent)
  return c === p || c.startsWith(p === '/' ? p : `${p}/`)
}

/** `value` as a quoted CMake argument. Backslashes, quotes, `$` and `;` would otherwise be escapes, variables, or list separators. */
export function cmakeQuote(value: string): string {
  return `"${value.replaceAll('\\', '\\\\').replaceAll('"', '\\"').replaceAll('$', '\\$').replaceAll(';', '\;')}"`
}
