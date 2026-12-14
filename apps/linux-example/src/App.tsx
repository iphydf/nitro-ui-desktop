import { Text, View } from 'nitro-ui-renderer'
import { toxAddress } from './toxProbe'

const address = toxAddress()

export function App() {
  return (
    <View style={{ background: '#f2f2f7' }} layout={{ flex: 1, flexDirection: 'column', padding: 24, gap: 12 }}>
      <Text fontSize={28} fontWeight="bold" color="#1c1c1e">
        Hello from Linux
      </Text>
      <View style={{ background: '#ffffff', cornerRadius: 12, borderColor: '#d1d1d6' }} layout={{ padding: 16, borderWidth: 1 }}>
        <Text fontSize={15} color="#3a3a3c">
          NitroUI on Hermes, drawn by Qt Quick.
        </Text>
      </View>
      <View style={{ background: '#ffffff', cornerRadius: 12, borderColor: '#d1d1d6' }} layout={{ padding: 16, gap: 6, borderWidth: 1 }}>
        <Text fontSize={13} fontWeight="semibold" color="#6c6c70">
          Tox ID
        </Text>
        <Text fontSize={15} color="#1c1c1e">
          {address}
        </Text>
      </View>
    </View>
  )
}
