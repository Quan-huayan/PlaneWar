// UIEvents.ixx — 游戏层 UI 事件定义（独立于游戏事件系统）
// 视图按钮经 UIEventBus 发出；UISystem 桥接转发为游戏事件（StarSurvivorGame::Initialize 注册）
export module StarSurvivor.Game.UIEvents;

export struct ResumeClickedEvent {};    // 暂停界面：继续游戏
export struct RestartClickedEvent {};   // 暂停/结束界面：重新开始
export struct MainMenuClickedEvent {};  // 暂停/结束/通关界面：返回主菜单
export struct StoryClickedEvent {};     // 通关界面：继续游玩（进入剧情场景）
