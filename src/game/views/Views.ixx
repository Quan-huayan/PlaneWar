export module StarSurvivor.Game.Views;
import GameFramework.UI.HUDState;

// 通用 UI 框架视图（下沉至 gameframework，经此 re-export 保持导入路径一致）
export import GameFramework.UI.Views.BaseView;
export import GameFramework.UI.Views.ButtonView;
export import GameFramework.UI.Views.ViewManager;

// 具体游戏视图
export import StarSurvivor.Game.Views.PauseView;
export import StarSurvivor.Game.Views.GameOverView;
export import StarSurvivor.Game.Views.GameStartView;
export import StarSurvivor.Game.Views.LevelSelectView;
export import StarSurvivor.Game.Views.HUDView;
export import StarSurvivor.Game.Views.HelpView;
export import StarSurvivor.Game.Views.UpgradeView;
export import StarSurvivor.Game.Views.GameEndView;
export import StarSurvivor.Game.Views.StoryView;
