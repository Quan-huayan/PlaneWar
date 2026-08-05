# 游戏贴图添加工作指南

## 1. 概述

本指南详细介绍如何为游戏中的玩家、敌人和掉落物添加贴图。基于项目的 ECS (Entity Component System) 架构，我们使用 `SpriteComponent` 来管理游戏对象的视觉表现，并通过 `ResourceManager` 来加载和管理贴图资源。

## 2. 贴图资源管理

### 2.1 资源目录结构

项目中的贴图资源应放置在以下目录：

```
assets/textures/
├── player/         # 玩家相关贴图
├── enemy/          # 敌人相关贴图
├── pickup/         # 掉落物相关贴图
├── bullet/         # 子弹相关贴图
└── environment/    # 环境相关贴图
```

### 2.2 贴图格式要求

- 支持的格式：PNG、JPG、BMP
- 推荐使用 PNG 格式以支持透明背景
- 建议贴图尺寸为 2 的幂次（如 32x32、64x64、128x128 等）以获得最佳渲染性能

## 3. 为玩家添加贴图

### 3.1 创建玩家实体并添加 SpriteComponent

```cpp
// 创建玩家实体
auto playerEntity = ECS::GetCoordinator().CreateEntity().lock();

// 添加变换组件（位置、旋转、缩放）
auto transform = playerEntity->AddComponent<TransformComponent>();
transform->position = {400.0f, 300.0f};  // 屏幕中心
transform->scale = {1.0f, 1.0f};

// 添加精灵组件
auto sprite = playerEntity->AddComponent<SpriteComponent>();

// 设置玩家贴图
sprite->SetAsset(L"assets/textures/player/player_ship.png");

// 设置贴图尺寸
sprite->SetSize(40, 40);  // 宽 40 像素，高 40 像素

// 设置初始颜色（可选）
sprite->SetColor(ColorF::White());

// 添加玩家组件
playerEntity->AddComponent<PlayerShipComponent>();
```

### 3.2 玩家贴图示例

| 贴图名称 | 路径 | 尺寸 | 用途 |
|---------|------|------|------|
| player_ship.png | assets/textures/player/ | 64x64 | 玩家主飞船 |
| player_ship_damaged.png | assets/textures/player/ | 64x64 | 玩家飞船受损状态 |
| player_ship_boost.png | assets/textures/player/ | 64x64 | 玩家飞船 boost 状态 |

### 3.3 动态修改玩家贴图

在游戏运行时，你可以根据游戏状态动态修改玩家贴图：

```cpp
// 在 PlayerShipComponent 中
auto sprite = GetComponent<SpriteComponent>();
if (sprite) {
    // 切换到受损状态贴图
    sprite->SetAsset(L"assets/textures/player/player_ship_damaged.png");
    
    // 或者只是改变颜色
    sprite->SetColor(ColorF::FromRGB(255, 100, 100));  // 红色，表示受损
}
```

## 4. 为敌人添加贴图

### 4.1 创建敌人实体并添加 SpriteComponent

```cpp
// 创建敌人实体
auto enemyEntity = ECS::GetCoordinator().CreateEntity().lock();

// 添加变换组件
auto transform = enemyEntity->AddComponent<TransformComponent>();
transform->position = {600.0f, 200.0f};  // 屏幕右侧
transform->scale = {1.0f, 1.0f};

// 添加精灵组件
auto sprite = enemyEntity->AddComponent<SpriteComponent>();

// 根据敌人类型设置不同贴图
enum class EnemyType { Scout, Interceptor, Boss };
EnemyType enemyType = EnemyType::Scout;

switch (enemyType) {
    case EnemyType::Scout:
        sprite->SetAsset(L"assets/textures/enemy/enemy_scout.png");
        sprite->SetSize(32, 32);
        break;
    case EnemyType::Interceptor:
        sprite->SetAsset(L"assets/textures/enemy/enemy_interceptor.png");
        sprite->SetSize(40, 40);
        break;
    case EnemyType::Boss:
        sprite->SetAsset(L"assets/textures/enemy/enemy_boss.png");
        sprite->SetSize(80, 80);
        break;
}

// 添加敌人组件
enemyEntity->AddComponent<EnemyComponent>(enemyType, 100, 50);  // 分数值 100，经验值 50
```

### 4.2 敌人贴图示例

| 贴图名称 | 路径 | 尺寸 | 用途 |
|---------|------|------|------|
| enemy_scout.png | assets/textures/enemy/ | 32x32 | 侦察兵敌人 |
| enemy_interceptor.png | assets/textures/enemy/ | 40x40 | 拦截机敌人 |
| enemy_destroyer.png | assets/textures/enemy/ | 48x48 | 驱逐舰敌人 |
| enemy_boss.png | assets/textures/enemy/ | 80x80 | Boss 敌人 |

## 5. 为掉落物添加贴图

### 5.1 创建掉落物实体并添加 SpriteComponent

```cpp
// 创建掉落物实体
auto pickupEntity = ECS::GetCoordinator().CreateEntity().lock();

// 添加变换组件
auto transform = pickupEntity->AddComponent<TransformComponent>();
transform->position = {400.0f, 200.0f};  // 掉落位置
transform->scale = {1.0f, 1.0f};

// 添加精灵组件
auto sprite = pickupEntity->AddComponent<SpriteComponent>();

// 根据掉落物类型设置不同贴图
enum class PickupType { Health, Shield, Energy, Weapon };
PickupType pickupType = PickupType::Health;

switch (pickupType) {
    case PickupType::Health:
        sprite->SetAsset(L"assets/textures/pickup/health_pickup.png");
        sprite->SetColor(ColorF::FromRGB(255, 100, 100));  // 红色
        break;
    case PickupType::Shield:
        sprite->SetAsset(L"assets/textures/pickup/shield_pickup.png");
        sprite->SetColor(ColorF::FromRGB(100, 100, 255));  // 蓝色
        break;
    case PickupType::Energy:
        sprite->SetAsset(L"assets/textures/pickup/energy_pickup.png");
        sprite->SetColor(ColorF::FromRGB(255, 255, 100));  // 黄色
        break;
    case PickupType::Weapon:
        sprite->SetAsset(L"assets/textures/pickup/weapon_pickup.png");
        sprite->SetColor(ColorF::FromRGB(100, 255, 100));  // 绿色
        break;
}

sprite->SetSize(24, 24);  // 掉落物尺寸

// 添加掉落物组件
auto pickup = pickupEntity->AddComponent<PickupComponent>();
pickup->type = pickupType;
pickup->value = 25.0f;  // 恢复值
pickup->lifetime = 10.0f;  // 10秒后消失
```

### 5.2 掉落物贴图示例

| 贴图名称 | 路径 | 尺寸 | 用途 |
|---------|------|------|------|
| health_pickup.png | assets/textures/pickup/ | 24x24 | 健康恢复掉落物 |
| shield_pickup.png | assets/textures/pickup/ | 24x24 | 护盾恢复掉落物 |
| energy_pickup.png | assets/textures/pickup/ | 24x24 | 能量恢复掉落物 |
| weapon_pickup.png | assets/textures/pickup/ | 24x24 | 武器升级掉落物 |

## 6. 高级贴图技巧

### 6.1 动画效果

你可以通过切换不同的贴图集来创建动画效果：

```cpp
// 简单的帧动画示例
std::vector<std::wstring> animationFrames = {
    L"assets/textures/player/player_ship_frame1.png",
    L"assets/textures/player/player_ship_frame2.png",
    L"assets/textures/player/player_ship_frame3.png"
};

int currentFrame = 0;
float animationSpeed = 0.1f;  // 每 0.1 秒切换一帧
float animationTimer = 0.0f;

void Update(float deltaTime) {
    animationTimer += deltaTime;
    if (animationTimer >= animationSpeed) {
        currentFrame = (currentFrame + 1) % animationFrames.size();
        sprite->SetAsset(animationFrames[currentFrame]);
        animationTimer = 0.0f;
    }
}
```

### 6.2 颜色 tint 效果

你可以通过修改 `SpriteComponent` 的颜色属性来实现各种视觉效果：

```cpp
// 受伤效果
sprite->SetColor(ColorF::FromRGB(255, 100, 100, 0.8f));  // 半透明红色

// 无敌效果（闪烁）
if (invincible) {
    float blink = std::sin(time * 10.0f) * 0.5f + 0.5f;
    sprite->SetColor(ColorF::FromRGB(255, 255, 255, blink));
}

// 护盾效果
sprite->SetColor(ColorF::FromRGB(100, 150, 255, 0.9f));  // 半透明蓝色
```

### 6.3 碰撞体与贴图同步

确保碰撞体与贴图尺寸匹配：

```cpp
// 添加碰撞组件
auto collision = entity->AddComponent<CollisionComponent>();

// 设置碰撞体尺寸与贴图尺寸匹配
collision->SetSize(sprite->GetWidth(), sprite->GetHeight());
```

## 7. 性能优化

### 7.1 资源缓存

`ResourceManager` 会自动缓存已加载的资源，避免重复加载。但对于大型贴图，你可以手动管理资源生命周期：

```cpp
// 预加载常用贴图
ResourceManager::GetInstance().LoadImmediate(L"assets/textures/player/player_ship.png");
ResourceManager::GetInstance().LoadImmediate(L"assets/textures/enemy/enemy_scout.png");

// 释放不再使用的贴图
ResourceManager::GetInstance().ReleaseResource(L"assets/textures/effects/explosion.png");
```

### 7.2 批处理渲染

当多个游戏对象使用相同贴图时，渲染系统会自动进行批处理，提高渲染效率。因此，建议：

- 对于相似的游戏对象（如多个相同类型的敌人），使用相同的贴图
- 考虑使用纹理图集（Texture Atlas）来减少绘制调用

## 8. 故障排除

### 8.1 常见问题及解决方案

| 问题 | 可能原因 | 解决方案 |
|------|---------|---------|
| 贴图不显示 | 路径错误 | 检查贴图路径是否正确，使用绝对路径或相对于可执行文件的路径 |
|  | 资源未加载 | 确保在使用贴图前已通过 ResourceManager 加载 |
| 贴图显示为白色方块 | 贴图格式不支持 | 尝试使用 PNG 格式 |
|  | 资源加载失败 | 检查控制台输出的错误信息 |
| 贴图位置不正确 | 变换组件设置错误 | 检查 transform->position 的值 |
|  | 渲染顺序问题 | 确保 SpriteComponent 已正确添加到实体 |
| 性能下降 | 贴图尺寸过大 | 减小贴图尺寸或使用纹理压缩 |
|  | 过多的绘制调用 | 使用纹理图集或减少同时显示的游戏对象数量 |

## 9. 示例代码

### 9.1 完整的玩家创建示例

```cpp
// 创建玩家实体
auto playerEntity = ECS::GetCoordinator().CreateEntity().lock();
playerEntity->SetName("Player");

// 添加变换组件
auto transform = playerEntity->AddComponent<TransformComponent>();
transform->position = {400.0f, 300.0f};
transform->scale = {1.0f, 1.0f};

// 添加精灵组件
auto sprite = playerEntity->AddComponent<SpriteComponent>();
sprite->SetAsset(L"assets/textures/player/player_ship.png");
sprite->SetSize(40, 40);
sprite->SetColor(ColorF::White());

// 添加物理组件
auto physics = playerEntity->AddComponent<PhysicsComponent>();
physics->mass = 1.0f;
physics->drag = 0.1f;

// 添加碰撞组件
auto collision = playerEntity->AddComponent<CollisionComponent>();
collision->SetSize(40, 40);

// 添加属性组件
auto property = playerEntity->AddComponent<PropertyComponent>();
property->AddProperty(PropertyType::Health, 100.0f, 100.0f);
property->AddProperty(PropertyType::Shield, 50.0f, 50.0f);
property->AddProperty(PropertyType::Energy, 100.0f, 100.0f);

// 添加武器组件
auto weapon = playerEntity->AddComponent<WeaponComponent>();
weapon->weaponType = WeaponComponent::WeaponType::Laser;
weapon->damage = 10.0f;
weapon->fireRate = 3.0f;
weapon->bulletSpeed = 400.0f;

// 添加玩家组件
auto player = playerEntity->AddComponent<PlayerShipComponent>();
player->shipType = PlayerShipComponent::ShipType::Guardian;
player->moveSpeed = 300.0f;
player->fireRate = 3.0f;

// 注册玩家实体
ECS::GetCoordinator().GetEventManager().Emit<EntityCreatedEvent>(playerEntity->GetID());
```

### 9.2 完整的敌人创建示例

```cpp
// 创建敌人实体
auto enemyEntity = ECS::GetCoordinator().CreateEntity().lock();
enemyEntity->SetName("Enemy");

// 添加变换组件
auto transform = enemyEntity->AddComponent<TransformComponent>();
transform->position = {600.0f, 200.0f};
transform->scale = {1.0f, 1.0f};

// 添加精灵组件
auto sprite = enemyEntity->AddComponent<SpriteComponent>();
sprite->SetAsset(L"assets/textures/enemy/enemy_scout.png");
sprite->SetSize(32, 32);
sprite->SetColor(ColorF::White());

// 添加物理组件
auto physics = enemyEntity->AddComponent<PhysicsComponent>();
physics->mass = 1.0f;
physics->drag = 0.1f;

// 添加碰撞组件
auto collision = enemyEntity->AddComponent<CollisionComponent>();
collision->SetSize(32, 32);

// 添加属性组件
auto property = enemyEntity->AddComponent<PropertyComponent>();
property->AddProperty(PropertyType::Health, 50.0f, 50.0f);

// 添加武器组件
auto weapon = enemyEntity->AddComponent<WeaponComponent>();
weapon->weaponType = WeaponComponent::WeaponType::Basic;
weapon->damage = 5.0f;
weapon->fireRate = 1.0f;
weapon->bulletSpeed = 300.0f;
weapon->friendly = false;  // 敌人的子弹对玩家有害

// 添加敌人组件
auto enemy = enemyEntity->AddComponent<EnemyComponent>(
    EnemyComponent::EnemyType::Scout, 10, 5  // 分数值 10，经验值 5
);
enemy->behavior = EnemyComponent::Behavior::Chase;
enemy->moveSpeed = 200.0f;
enemy->sightRange = 300.0f;
enemy->attackRange = 200.0f;

// 注册敌人实体
ECS::GetCoordinator().GetEventManager().Emit<EntityCreatedEvent>(enemyEntity->GetID());
```

## 10. 总结

通过本指南，你应该已经了解如何：

1. 组织和管理游戏贴图资源
2. 为玩家、敌人和掉落物添加贴图
3. 实现基本的动画和视觉效果
4. 优化贴图相关的性能问题
5. 排查常见的贴图显示问题

使用 `SpriteComponent` 和 `ResourceManager`，你可以轻松为游戏对象添加视觉表现，并通过各种技巧实现丰富的视觉效果。记得根据游戏需求选择合适的贴图尺寸和格式，以确保游戏的视觉质量和运行性能。