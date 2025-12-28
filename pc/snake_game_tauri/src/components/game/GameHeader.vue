<template>
  <div class="w-full max-w-4xl mb-4 flex justify-between items-start text-white">
    <div class="flex items-center space-x-4">
      <button
        @click="$emit('back')"
        class="px-4 py-2 bg-gray-700 rounded-lg hover:bg-gray-600 transition"
      >
        ← 返回
      </button>
      <div class="flex items-center space-x-2">
        <div :class="['w-3 h-3 rounded-full', totalPlayers > 0 ? 'bg-green-500' : 'bg-red-500']"></div>
        <span>{{ totalPlayers > 0 ? '已连接' : '未连接' }} ({{ totalPlayers }} 人)</span>
      </div>
    </div>
    <div class="flex space-x-4 text-sm">
      <div class="bg-gray-800 px-3 py-2 rounded">状态: {{ gameStatusLabel }}</div>
      <div class="bg-gray-800 px-3 py-2 rounded flex items-center space-x-3">
        <span>速度: {{ gameSpeed }}ms</span>
        <button @click="$emit('open-config')" class="px-3 py-1.5 bg-blue-600 rounded hover:bg-blue-500">配置</button>
      </div>
    </div>
  </div>
</template>

<script setup>
const props = defineProps({
  totalPlayers: { type: Number, required: true },
  gameStatusLabel: { type: String, required: true },
  gameSpeed: { type: Number, required: true },
})
// emits: back, open-config
</script>
