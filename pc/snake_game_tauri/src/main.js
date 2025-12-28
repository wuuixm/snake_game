import { createApp } from "vue";
import { createPinia } from "pinia";
import persistedState from "pinia-plugin-persistedstate";
import router from "./router";
import App from "./App.vue";
import "./style.css";

const pinia = createPinia();
pinia.use(persistedState);

const app = createApp(App);
app.use(pinia);
app.use(router);
app.mount("#app");
