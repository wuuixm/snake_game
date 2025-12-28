<template>
  <div
    v-if="gameStatus === 'over'"
    class="absolute inset-0 flex items-center justify-center bg-black bg-opacity-60 rounded-2xl"
  >
    <div class="bg-gray-900 bg-opacity-90 rounded-xl p-6 text-center space-y-4 shadow-lg w-full max-w-md mx-4">
      <div class="text-xl font-bold text-white">游戏结束</div>
      <div v-if="!showPostGameChoice" class="text-sm text-gray-300">
        等待所有玩家退出... ({{ pendingQuitCount }}/{{ playerCount }})
      </div>
      <div v-else class="flex items-center justify-center gap-4">
        <button
          @click="$emit('restart')"
          class="px-6 py-3 bg-green-500 text-white rounded-lg hover:bg-green-600 transition font-semibold"
        >
          🔄 重新开始
        </button>
        <button
          @click="$emit('back')"
          class="px-6 py-3 bg-gray-600 text-white rounded-lg hover:bg-gray-700 transition font-semibold"
        >
          🏠 返回菜单
        </button>
      </div>
    </div>
  </div>
</template>

<script setup>
const props = defineProps({
  gameStatus: { type: String, default: null },
  showPostGameChoice: { type: Boolean, default: false },
  pendingQuitCount: { type: Number, default: 0 },
  playerCount: { type: Number, default: 0 },
})
// emits: restart, back
</script>
