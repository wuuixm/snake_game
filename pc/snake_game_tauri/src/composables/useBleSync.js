import { watch } from 'vue'

export function useBleSync({ bluetoothStore, onDirection, onControl }) {
    const stop = watch(
        () => bluetoothStore.sessions,
        (sessions) => {
            Object.entries(sessions).forEach(([deviceId, session]) => {
                const { direction, control } = session.gameState
                // 将最新输入写回游戏逻辑后立即清空，避免重复消费
                if (direction) {
                    onDirection?.(deviceId, direction)
                    session.gameState.direction = null
                }
                if (control) {
                    onControl?.(deviceId, control)
                    session.gameState.control = null
                }
            })
        },
        { deep: true }
    )

    return { stop }
}
