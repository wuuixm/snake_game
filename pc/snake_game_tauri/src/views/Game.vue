<template>
  <div class="min-h-screen bg-gray-900 flex flex-col p-4">
    <GameHeader
      :totalPlayers="totalPlayers"
      :gameStatusLabel="gameStatusLabel"
      :gameSpeed="gameSpeed"
      @back="goBack"
      @open-config="showConfig = true"
    />

    <!-- 主内容区域：游戏画布 + 玩家列表 -->
    <div class="flex flex-1 gap-6 items-start justify-center">
      <!-- 游戏画布 -->
      <div class="relative bg-gray-800 rounded-2xl shadow-2xl p-4">
        <canvas
          ref="gameCanvas"
          :width="canvasWidth"
          :height="canvasHeight"
          class="border-4 border-green-500 rounded-lg"
        ></canvas>

        <GameOverOverlay
          :gameStatus="gameStatus"
          :showPostGameChoice="showPostGameChoice"
          :pendingQuitCount="playersQuitCount"
          :playerCount="players.length"
          @restart="restartGame"
          @back="goBack"
        />
      </div>

      <!-- 玩家列表（右侧） -->
      <div class="flex-shrink-0 max-h-[600px] overflow-y-auto">
        <PlayerList
          :players="players"
          :gameStatus="gameStatus"
          :prepareStatus="prepareStatus"
          :countdown="countdown"
          :readyCount="readyCount"
          :totalPlayers="totalPlayers"
        />
      </div>
    </div>

    <ConfigModal
      v-if="showConfig"
      :minSpeed="MIN_SPEED"
      :maxSpeed="MAX_SPEED"
      @apply="onConfigApply"
      @close="showConfig = false"
    />
  </div>
</template>

<script setup>
import { ref, computed, onMounted, onUnmounted, watch } from 'vue'
import { useRouter } from 'vue-router'
import { useBluetoothStore } from '../store/bluetooth'
import { useConfigStore } from '../store/config'
import { useGameEngine } from '../composables/useGameEngine'
import { useBleSync } from '../composables/useBleSync'
import { MIN_SPEED, MAX_SPEED, DEFAULT_SPEED } from '../constants/game'
import GameHeader from '../components/game/GameHeader.vue'
import GameOverOverlay from '../components/game/GameOverOverlay.vue'
import PlayerList from '../components/game/PlayerList.vue'
import ConfigModal from '../components/game/ConfigModal.vue'

const router = useRouter()
const bluetoothStore = useBluetoothStore()
const configStore = useConfigStore()

const gameCanvas = ref(null)
const canvasWidth = computed(() => configStore.canvasWidth)
const canvasHeight = computed(() => configStore.canvasHeight)

const gameSpeed = computed({
  get: () => configStore.gameSpeed || DEFAULT_SPEED,
  set: (val) => { configStore.setGameSpeed(val) }
})

const showConfig = ref(false)

const {
  players,
  prepareStatus,
  countdown,
  gameStatus,
  readyCount,
  totalPlayers,
  showPostGameChoice,
  isRunning,
  gameStatusLabel,
  drawGame,
  initPlayers,
  handleDirection,
  handleControl,
  restartGame,
  stopTimers,
} = useGameEngine({ bluetoothStore, canvasRef: gameCanvas, gameSpeedRef: gameSpeed })

const playersQuitCount = computed(() => players.value.filter(p => p.wantsQuit).length)

const { stop: stopBleSync } = useBleSync({
  bluetoothStore,
  onDirection: handleDirection,
  onControl: handleControl,
})

// 离开游戏：停计时 + 停同步 + 清状态
const goBack = () => {
  stopTimers()
  isRunning.value = false
  bluetoothStore.resetGameState()
  router.push('/')
}

// 配置保存后：如果游戏还未开始，重新初始化玩家颜色；然后重绘
const onConfigApply = () => {
  if (!isRunning.value && players.value.length > 0) {
    // 游戏未开始，更新玩家颜色
    players.value.forEach((player, idx) => {
      const colors = configStore.playerColors || []
      player.color = colors[idx % colors.length]
    })
  }
  drawGame()
}

// 监听配置变化，重绘画布（针对网格/画布尺寸/颜色改变）
watch(() => [configStore.canvasWidth, configStore.canvasHeight, configStore.gridSize, configStore.playerColors], () => {
  drawGame()
}, { deep: true })

onMounted(() => {
  initPlayers()
  drawGame()
})

onUnmounted(() => {
  stopTimers()
  stopBleSync?.()
})
</script>