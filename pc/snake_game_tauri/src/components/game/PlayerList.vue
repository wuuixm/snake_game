<template>
  <div class="w-64 text-white">
    <!-- 状态栏 -->
    <div class="mb-4 p-3 bg-gray-800 rounded-lg border border-gray-700">
      <span class="text-yellow-300 block" v-if="prepareStatus === 'waiting' && !gameStatus">等待准备... [{{ readyCount }}/{{ totalPlayers }}]</span>
      <span class="text-orange-400 text-lg font-bold block" v-if="prepareStatus === 'countdown'">倒计时 {{ countdown }}</span>
      <span class="text-green-400 text-lg font-bold animate-pulse block" v-if="prepareStatus === 'ready'">🎮 准备开始！</span>
    </div>

    <!-- 玩家列表 -->
    <div class="space-y-2">
      <div
        v-for="player in players"
        :key="player.deviceId"
        class="bg-gray-800 rounded-lg p-3 border border-gray-700 hover:border-gray-600 transition"
      >
        <div class="flex items-center justify-between mb-2">
          <div class="flex items-center space-x-2 flex-1 min-w-0">
            <span class="w-3 h-3 rounded-full flex-shrink-0" :style="{ background: player.color }"></span>
            <span class="font-semibold truncate text-sm">{{ player.name }}</span>
          </div>
          <span class="text-xs flex-shrink-0 ml-2" :class="player.alive ? 'text-green-400' : 'text-red-400'">
            {{ player.alive ? '✓' : '✗' }}
          </span>
        </div>
        <div class="flex justify-between text-xs text-gray-300">
          <span>{{ player.score }}</span>
          <span v-if="gameStatus === 'over' && player.wantsQuit" class="text-orange-400">已退</span>
          <span v-else-if="player.ready" class="text-green-400">准备</span>
          <span v-else class="text-yellow-300">等待</span>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
const props = defineProps({
  players: { type: Array, default: () => [] },
  gameStatus: { type: String, default: null },
  prepareStatus: { type: String, default: 'waiting' },
  countdown: { type: Number, default: null },
  readyCount: { type: Number, default: 0 },
  totalPlayers: { type: Number, default: 0 },
})
</script>
