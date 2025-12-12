#include <iostream>
#include <vector>
#include <memory>
#include <concepts>

// 1. 이벤트 타입 비트마스크 정의
enum class ComponentFlags : uint8_t
{
    None = 0,
    Start = 1 << 0,
    Update = 1 << 1,
    Render = 1 << 2
};

// 비트마스크 연산자 오버로딩 (편의성)
constexpr bool operator&(ComponentFlags lhs, ComponentFlags rhs)
{
    return static_cast<uint8_t>(lhs) & static_cast<uint8_t>(rhs);
}
constexpr ComponentFlags operator|(ComponentFlags lhs, ComponentFlags rhs)
{
    return static_cast<ComponentFlags>(static_cast<uint8_t>(lhs) | static_cast<uint8_t>(rhs));
}

// -----------------------------------------------------------

// 2. 엔진이 관리할 최상위 기본 클래스
class Component
{
public:
    virtual ~Component() = default;

    // 기본 구현은 비어있음 (주소 비교를 위해 정의는 필수)
    virtual void Start() {}
    virtual void Update(float dt) {}
    virtual void Render() {}

    // 현재 활성화된 함수가 무엇인지 저장하는 플래그
    ComponentFlags flags = ComponentFlags::None;
};

// -----------------------------------------------------------

// 3. 오버라이드 확인 로직 (이전 답변의 C++20 consteval 활용)
template <typename Base, typename Derived, typename... Args>
consteval bool is_func_overridden(void (Base::* base_func)(Args...), void (Derived::* derived_func)(Args...))
{
    return base_func != static_cast<void (Base::*)(Args...)>(derived_func);
}

// -----------------------------------------------------------

// 4. 중간 템플릿 클래스 (CRTP) - 여기가 마법이 일어나는 곳
// T: 유저가 만들 클래스 (Derived)
template <typename T>
class Script : public Component {
public:
    Script() {
        // 컴파일 타임에 오버라이드 여부를 계산하여 상수에 저장
        constexpr bool hasStart = is_func_overridden(&Component::Start, &T::Start);
        constexpr bool hasUpdate = is_func_overridden(&Component::Update, &T::Update);
        constexpr bool hasRender = is_func_overridden(&Component::Render, &T::Render);

        // 런타임 플래그에 적용
        if constexpr (hasStart)
        {
            this->flags = this->flags | ComponentFlags::Start;
        }

        if constexpr (hasUpdate)
        {
            this->flags = this->flags | ComponentFlags::Update;
        }

        if constexpr (hasRender)
        {
            this->flags = this->flags | ComponentFlags::Render;
        }
    }
};

// -----------------------------------------------------------

// 5. 유저 스크립트 작성 예시

// 예제 A: Update만 구현한 플레이어
class PlayerController : public Script<PlayerController>
{
public:
    void Update(float dt) override
    {
        std::cout << "[Player] Update Logic... dt: " << dt << std::endl;
    }
};

// 예제 B: Start와 Render만 구현한 UI
class UIManager : public Script<UIManager>
{
public:
    void Start() override
    {
        std::cout << "[UI] Start Logic..." << std::endl;
    }

    void Render() override
    {
        std::cout << "[UI] Rendering..." << std::endl;
    }
};

// 예제 C: 아무것도 안 하는 더미
class Dummy : public Script<Dummy>
{

};

// -----------------------------------------------------------

// 6. 엔진 메인 루프 시뮬레이션
int main()
{
    std::vector<std::unique_ptr<Component>> gameObjects;

    gameObjects.push_back(std::make_unique<PlayerController>());
    gameObjects.push_back(std::make_unique<UIManager>());
    gameObjects.push_back(std::make_unique<Dummy>());

    std::cout << "=== Game Loop Start ===\n" << std::endl;

    // --- Start Phase ---
    std::cout << "--- Start Frame ---" << std::endl;
    for (auto& obj : gameObjects)
    {
        // 비트 플래그 검사: Start가 켜져 있을 때만 가상 함수 호출
        if (obj->flags & ComponentFlags::Start)
        {
            obj->Start();
        }
    }

    // --- Update Phase ---
    std::cout << "\n--- Update Frame ---" << std::endl;
    float deltaTime = 0.016f;
    for (auto& obj : gameObjects)
    {
        // 비트 플래그 검사: Update가 켜져 있을 때만 호출!
        // PlayerController는 호출되고, UIManager와 Dummy는 호출조차 안 됨 (성능 이득)
        if (obj->flags & ComponentFlags::Update)
        {
            obj->Update(deltaTime);
        }
    }

    // --- Render Phase ---
    std::cout << "\n--- Render Frame ---" << std::endl;
    for (auto& obj : gameObjects)
    {
        if (obj->flags & ComponentFlags::Render)
        {
            obj->Render();
        }
    }

    return 0;
}