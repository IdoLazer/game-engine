#include "Player.h"
#include "Commands/MovementInputHandler.h"

// --- Type Registration ---

BEGIN_TYPE_REGISTER(Player)
    REGISTER_PROPERTY(Engine::Vec2, Direction, &Player::m_direction)
    REGISTER_PROPERTY(int, InitialTailLength, &Player::m_initialTailLength)
    REGISTER_PROPERTY(float, MoveSpeed, &Player::m_moveSpeed)
END_TYPE_REGISTER()

using namespace Engine;

// --- Lifecycle ---

void Player::Initialize()
{
    // Call parent to sync grid→world and register with grid
    GridEntity::Initialize();

    // Set up movement timer
    m_moveTimer = Timer{1.0f / m_moveSpeed, [this]()
                        { Move(); }, true};

    // Create initial tail segments
    m_tailGridPositions.reserve(m_initialTailLength);
    for (int i = 0; i < m_initialTailLength; ++i)
    {
        Vec2 tailGridPosition = Vec2(m_gridPosition.x - (i + 1) * m_direction.x, m_gridPosition.y - (i + 1) * m_direction.y);
        m_tailGridPositions.push_back(tailGridPosition);
    }
}

void Player::OnDestroy()
{
    m_tailGridPositions.clear();
}

void Player::Update(float deltaTime)
{
    m_moveTimer.Update(deltaTime);
}

void Player::Render() const
{
    // Draw Player head using inherited world coordinates (automatically synced from grid position)
    Renderer2D::DrawTile(m_worldPosition, m_worldSize, m_color);

    // Draw tail segments
    for (const Vec2 &tailGridPosition : m_tailGridPositions)
    {
        Renderer2D::DrawTile(m_grid->GridToWorld(tailGridPosition), m_worldSize, m_color);
    }
}

// --- Game Logic ---

void Player::Move()
{
    // Process any queued commands before moving
    ProcessQueuedCommand();

    if (m_growTailOnNextMove)
    {
        m_tailGridPositions.push_back(m_gridPosition);
        m_growTailOnNextMove = false;
    }
    // Move the tail segments by shifting them forward and placing the previous head position at the front
    if (!m_tailGridPositions.empty())
    {
        std::rotate(m_tailGridPositions.rbegin(), m_tailGridPositions.rbegin() + 1, m_tailGridPositions.rend());
        m_tailGridPositions.front() = m_gridPosition;
    }

    // Update grid position (this automatically updates world position via inheritance)
    SetGridPosition(m_gridPosition + m_direction);
    m_updateMoveThisFrame = false;
}

void Player::Grow()
{
    m_growTailOnNextMove = true;
}

bool Player::CheckSelfCollision() const
{
    // Check if the player has collided with its own tail
    for (const Vec2 &tailGridPosition : m_tailGridPositions)
    {
        if (m_gridPosition == tailGridPosition)
            return true;
    }
    return false;
}

// --- Accessors ---

const std::vector<Vec2> &Player::GetTailGridPositions() const { return m_tailGridPositions; }
Vec2 Player::GetDirection() const { return m_direction; }
void Player::SetInputHandler(MovementInputHandler *handler) { m_inputHandler = handler; }
void Player::SetInitialTailLength(int length) { m_initialTailLength = length; }
void Player::SetMoveSpeed(float speed) { m_moveSpeed = speed; }

void Player::SetDirection(const Vec2 &dir)
{
    // Only set direction if it won't cause immediate reversal
    if (m_direction == -dir)
        return;
    m_updateMoveThisFrame = true;
    m_direction = dir;
}

// --- Internal ---

void Player::ProcessQueuedCommand()
{
    if (m_inputHandler && m_inputHandler->HasQueuedMovementCommands())
    {
        auto command = m_inputHandler->GetNextMovementCommand();
        if (command)
        {
            command->Execute();
        }
    }
}
