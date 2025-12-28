<template>
  <div class="fixed inset-0 z-50 flex items-center justify-center">
    <div class="absolute inset-0 bg-black/60" @click="$emit('close')"></div>
    <div class="relative bg-gray-800 text-white rounded-xl shadow-2xl w-[480px] max-w-[90vw] p-5">
      <div class="flex items-center justify-between mb-4">
        <h2 class="text-lg font-semibold">游戏配置</h2>
        <button @click="$emit('close')" class="px-2 py-1 rounded hover:bg-gray-700">✕</button>
      </div>

      <div class="space-y-4">
        <div class="bg-gray-900 rounded-lg p-3">
          <label class="block text-sm text-gray-300 mb-2">速度（毫秒/步）</label>
          <div class="flex items-center space-x-3">
            <input
              type="range"
              :min="minSpeed"
              :max="maxSpeed"
              step="10"
              v-model.number="localSpeed"
              class="flex-1"
            />
            <span class="w-16 text-right">{{ localSpeed }}</span>
          </div>
          <p class="text-xs text-gray-400 mt-1">范围：{{ minSpeed }} - {{ maxSpeed }}</p>
        </div>

        <div class="grid grid-cols-2 gap-3">
          <div class="bg-gray-900 rounded-lg p-3">
            <label class="block text-sm text-gray-300 mb-2">画布宽度（px）</label>
            <input type="number" v-model.number="localCanvasWidth" class="w-full bg-gray-800 rounded px-2 py-1" />
            <p class="text-xs text-gray-400 mt-1">会自动对齐到网格大小的倍数</p>
          </div>
          <div class="bg-gray-900 rounded-lg p-3">
            <label class="block text-sm text-gray-300 mb-2">画布高度（px）</label>
            <input type="number" v-model.number="localCanvasHeight" class="w-full bg-gray-800 rounded px-2 py-1" />
            <p class="text-xs text-gray-400 mt-1">会自动对齐到网格大小的倍数</p>
          </div>
          <div class="bg-gray-900 rounded-lg p-3">
            <label class="block text-sm text-gray-300 mb-2">网格大小（px）</label>
            <input type="number" v-model.number="localGridSize" class="w-full bg-gray-800 rounded px-2 py-1" />
            <p class="text-xs text-gray-400 mt-1">推荐 10~80，改变会重算网格对齐</p>
          </div>
          <div class="bg-gray-900 rounded-lg p-3">
            <label class="block text-sm text-gray-300 mb-2">最多食物数</label>
            <input type="number" v-model.number="localMaxFoods" class="w-full bg-gray-800 rounded px-2 py-1" />
          </div>
        </div>

        <div class="bg-gray-900 rounded-lg p-3">
          <label class="block text-sm text-gray-300 mb-2">玩家颜色（选择最多6个）</label>
          <div class="space-y-2">
            <div v-for="(color, idx) in localColors" :key="idx" class="flex items-center space-x-2">
              <div class="w-6 h-6 rounded border-2 border-gray-600" :style="{ backgroundColor: color }"></div>
              <span class="text-xs text-gray-400 flex-1">玩家 {{ idx + 1 }}</span>
              <div class="flex space-x-1 flex-wrap gap-1">
                <button
                  v-for="preset in PREDEFINED_COLORS"
                  :key="preset.value"
                  @click="localColors[idx] = preset.value"
                  class="w-5 h-5 rounded border border-gray-500 hover:border-white transition"
                  :style="{ backgroundColor: preset.value }"
                  :title="preset.name"
                ></button>
              </div>
              <button
                v-if="localColors.length > 1"
                @click="localColors.splice(idx, 1)"
                class="px-2 py-0.5 text-xs bg-red-700 rounded hover:bg-red-600"
              >
                删除
              </button>
            </div>
          </div>
          <button
            v-if="localColors.length < 6"
            @click="localColors.push('#ffffff')"
            class="mt-2 px-3 py-1.5 text-xs bg-blue-600 rounded hover:bg-blue-500"
          >
            + 添加颜色
          </button>
        </div>
      </div>

      <div class="flex justify-end space-x-2 mt-6">
        <button @click="$emit('close')" class="px-3 py-2 rounded bg-gray-700 hover:bg-gray-600">取消</button>
        <button @click="apply" class="px-3 py-2 rounded bg-green-600 hover:bg-green-500">保存</button>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, watchEffect, computed, onMounted } from 'vue'
import { useConfigStore } from '../../store/config'
import { useBluetoothStore } from '../../store/bluetooth'
import { MIN_SPEED, MAX_SPEED, PREDEFINED_COLORS } from '../../constants/game'

const emits = defineEmits(['close', 'apply'])
const props = defineProps({
  minSpeed: { type: Number, default: MIN_SPEED },
  maxSpeed: { type: Number, default: MAX_SPEED },
})

const configStore = useConfigStore()
const bluetoothStore = useBluetoothStore()

const localSpeed = ref(configStore.gameSpeed)
const localCanvasWidth = ref(configStore.canvasWidth)
const localCanvasHeight = ref(configStore.canvasHeight)
const localGridSize = ref(configStore.gridSize)
const localMaxFoods = ref(configStore.maxFoods)
const localColors = ref([...configStore.playerColors])

// 根据连接设备数动态调整颜色数量
onMounted(() => {
  const connectedCount = bluetoothStore.connectedDevices.length
  if (connectedCount > 0) {
    // 颜色槽与连接玩家对齐，避免多人时颜色复用
    if (localColors.value.length < connectedCount) {
      // 补充颜色
      while (localColors.value.length < connectedCount) {
        localColors.value.push(PREDEFINED_COLORS[localColors.value.length % PREDEFINED_COLORS.length].value)
      }
    } else if (localColors.value.length > connectedCount) {
      // 截断颜色
      localColors.value = localColors.value.slice(0, connectedCount)
    }
  }
})

watchEffect(() => {
  localSpeed.value = configStore.gameSpeed
  localCanvasWidth.value = configStore.canvasWidth
  localCanvasHeight.value = configStore.canvasHeight
  localGridSize.value = configStore.gridSize
  localMaxFoods.value = configStore.maxFoods
})

const apply = () => {
  configStore.setGameSpeed(localSpeed.value)
  configStore.setGridSize(localGridSize.value)
  configStore.setCanvasWidth(localCanvasWidth.value)
  configStore.setCanvasHeight(localCanvasHeight.value)
  configStore.setMaxFoods(localMaxFoods.value)
  if (localColors.value.length > 0) {
    configStore.setPlayerColors(localColors.value)
  }
  emits('apply')
  emits('close')
}
</script>
