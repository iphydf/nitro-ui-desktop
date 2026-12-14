import { Platform as CorePlatform } from 'nitro-ui-core'

export type PlatformOS = 'ios' | 'android' | 'linux'

export interface LinuxPlatform {
  /** The platform the app runs on. Replaced with `'linux'` in Linux bundles. */
  readonly OS: PlatformOS
  /**
   * Returns the value for the current platform.
   * On Linux, returns `linux` when provided and falls back to `ios` otherwise.
   */
  select<IOS, Android>(values: { ios: IOS; android: Android }): IOS | Android
  select<IOS, Android, Linux>(values: { ios: IOS; android: Android; linux: Linux }): IOS | Android | Linux
  select<IOS, Android, Linux>(values: { ios: IOS; android: Android; linux?: Linux }): IOS | Android | Linux
}

function readCoreOS(): PlatformOS {
  const value: string = CorePlatform.OS
  if (value === 'linux') return 'linux'
  if (value === 'android') return 'android'
  return 'ios'
}

function selectPlatform<IOS, Android>(values: { ios: IOS; android: Android }): IOS | Android
function selectPlatform<IOS, Android, Linux>(values: { ios: IOS; android: Android; linux: Linux }): IOS | Android | Linux
function selectPlatform<IOS, Android, Linux>(values: { ios: IOS; android: Android; linux?: Linux }): IOS | Android | Linux
function selectPlatform<IOS, Android, Linux>(values: { ios: IOS; android: Android; linux?: Linux }): IOS | Android | Linux {
  const os = readCoreOS()
  if (os === 'linux') {
    if (values.linux !== undefined) {
      return values.linux
    }
    return values.ios
  }
  return CorePlatform.select(values)
}

export const Platform: LinuxPlatform = {
  get OS(): PlatformOS {
    return readCoreOS()
  },
  select: selectPlatform,
}
