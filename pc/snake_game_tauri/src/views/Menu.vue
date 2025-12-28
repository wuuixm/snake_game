<template>
  <div class="min-h-screen bg-gradient-to-br from-green-400 to-blue-500 flex items-center justify-center p-8">
    <div class="bg-white rounded-2xl shadow-2xl p-8 max-w-md w-full">
      <h1 class="text-4xl font-bold text-center mb-8 text-gray-800">
        🐍 联机贪吃蛇
      </h1>

      <!-- 顶部动作：扫描按钮 -->
      <div class="mb-4">
        <button
          @click="scanDevices"
          :disabled="bluetoothStore.isScanning"
          class="w-full py-3 bg-blue-500 text-white rounded-lg font-semibold hover:bg-blue-600 transition disabled:bg-gray-300 disabled:cursor-not-allowed"
        >
          {{ bluetoothStore.isScanning ? '扫描中...' : '🔍 扫描蓝牙设备' }}
        </button>
      </div>

      <!-- 已连接列表 -->
      <div class="mb-6 p-4 bg-green-100 rounded-lg space-y-3">
        <div class="flex items-center justify-between">
          <div>
            <p class="text-sm text-gray-600">已连接设备 ({{ connectedDevices.length }})</p>
          </div>
          <button
            @click="disconnectAll"
            :disabled="connectedDevices.length === 0"
            class="px-3 py-2 bg-red-500 text-white rounded-lg hover:bg-red-600 transition disabled:bg-gray-300 disabled:cursor-not-allowed"
          >
            全部断开
          </button>
        </div>
        <div v-if="connectedDevices.length > 0" class="space-y-2 max-h-48 overflow-y-auto">
          <div
            v-for="dev in connectedDevices"
            :key="dev.id"
            class="flex items-center justify-between p-3 bg-white rounded border border-green-200"
          >
            <div>
              <p class="font-semibold text-green-700">{{ dev.name }}</p>
              <p class="text-xs text-gray-500">{{ dev.id }}</p>
            </div>
            <button
              @click="disconnect(dev.id)"
              class="px-3 py-1 bg-red-500 text-white rounded hover:bg-red-600 text-sm"
            >
              断开
            </button>
          </div>
        </div>
        <p v-else class="text-sm text-gray-500">当前未连接设备，点击上方扫描并连接。</p>
      </div>

      <!-- 可连接设备列表 -->
      <div class="mb-6">
        <h2 class="text-sm font-semibold text-gray-700 mb-2">可连接设备</h2>
        <div v-if="bluetoothStore.devices.length > 0" class="space-y-2 max-h-64 overflow-y-auto">
          <div
            v-for="device in bluetoothStore.devices"
            :key="device.id"
            class="p-3 border-2 border-gray-200 rounded-lg flex items-center justify-between"
            :class="connectedIds.has(device.id) ? 'bg-gray-100 cursor-not-allowed' : 'hover:border-blue-500 hover:bg-blue-50 cursor-pointer transition'"
          >
            <div>
              <p class="font-medium">{{ device.name }}</p>
              <p class="text-xs text-gray-500">{{ device.id }}</p>
            </div>
            <button
              @click="connectToDevice(device.id)"
              :disabled="connectedIds.has(device.id) || connectingDeviceId === device.id"
              class="px-3 py-1 bg-blue-500 text-white rounded hover:bg-blue-600 disabled:bg-gray-300 disabled:text-gray-600 text-sm transition flex items-center space-x-1"
            >
              <span v-if="connectingDeviceId === device.id" class="inline-block animate-spin">⟳</span>
              <span>{{ connectedIds.has(device.id) ? '已连接' : connectingDeviceId === device.id ? '连接中...' : '连接' }}</span>
            </button>
          </div>
        </div>
        <p v-else-if="!bluetoothStore.isScanning" class="text-center text-gray-500 py-8">
          点击“扫描蓝牙设备”获取列表
        </p>
      </div>

      <!-- 开始游戏按钮 -->
      <button
        @click="startGame"
        :disabled="connectedDevices.length === 0"
        class="w-full py-4 bg-gradient-to-r from-green-500 to-green-600 text-white rounded-lg font-bold text-lg hover:from-green-600 hover:to-green-700 transition disabled:from-gray-300 disabled:to-gray-400 disabled:cursor-not-allowed shadow-lg"
      >
        {{ connectedDevices.length > 0 ? '🎮 开始游戏' : '⚠️ 请先连接设备' }}
      </button>
      <!-- 错误提示 -->
      <div v-if="error" class="mt-4 p-4 bg-red-100 border border-red-400 text-red-700 rounded-lg">
        {{ error }}
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, computed } from 'vue'
import { useRouter } from 'vue-router'
import { useBluetoothStore } from '../store/bluetooth'

const router = useRouter()
const bluetoothStore = useBluetoothStore()
const error = ref(null)
const gameSpeed = ref(150)  // 默认150ms（菜单可调到600）
const connectedDevices = computed(() => bluetoothStore.connectedDevices)
const connectedIds = computed(() => new Set(bluetoothStore.connectedIds))
const connectingDeviceId = ref(null)  // 跟踪当前正在连接的设备ID

// 扫描设备
const scanDevices = async () => {
  try {
    error.value = null
    await bluetoothStore.scanDevices()
    if (bluetoothStore.devices.length === 0) {
      error.value = '未找到Snake_Pad_开头的设备，请确保ESP32已开启并在附近'
    }
  } catch (e) {
    error.value = '扫描失败: ' + (e.message || e || '未知错误')
  }
}

// 连接到设备
const connectToDevice = async (deviceId) => {
  try {
    error.value = null
    if (connectedIds.value.has(deviceId)) return
    connectingDeviceId.value = deviceId  // 设置加载状态
    await bluetoothStore.connectDevice(deviceId)
  } catch (e) {
    error.value = '连接失败: ' + (e.message || e || '未知错误')
  } finally {
    connectingDeviceId.value = null  // 清除加载状态
  }
}

// 断开连接
const disconnect = async (deviceId) => {
  try {
    error.value = null
    await bluetoothStore.disconnectDevice(deviceId)
  } catch (e) {
    error.value = '断开失败: ' + e.message
  }
}

const disconnectAll = async () => {
  try {
    error.value = null
    await bluetoothStore.disconnectDevice(null)
  } catch (e) {
    error.value = '断开失败: ' + e.message
  }
}

// 开始游戏
const startGame = async () => {
  if (connectedDevices.value.length === 0) return
  // 同步门闸：先确保监听器已注册
  await bluetoothStore.ensureBleListener()
  // 保存游戏速度并进入游戏
  bluetoothStore.gameSpeed = gameSpeed.value
  router.push('/game')
}
</script>