#include "raylib.h"

#include <math.h>

#define PLAYER_MAX_LIFE 5
#define LINES_OF_BRICKS 10
#define BRICKS_PER_LINE 32
#define BALL_SPEED 300.0f

typedef struct Player
{
	Vector2 position;
	Vector2 size;
	float speed;
	int life;
} Player;

typedef struct Ball
{
	Vector2 position;
	Vector2 velocity;
	float radius;
	Color color;
	bool active;
} Ball;

typedef struct Brick
{
	Vector2 position;
	Color color;
	bool active;
} Brick;

static const int screenWidth = 1024;
static const int screenHeight = 768;
static const int brickSize = 32;

static bool isGameOver = false;
static bool isGamePaused = false;

static int score = 0;

static Player player = { 0 };
static Ball ball = { 0 };
static Brick brick[LINES_OF_BRICKS][BRICKS_PER_LINE] = { 0 };

static void Run(void);
static void Loop(void);
static void Draw(void);
static void Update(void);
static void InitGame(void);
static void RenderGame(void);
static void GameReset(void);

static void RenderPlayer(void);
static void PlayerLogic(void);
static void MovePlayer(float x);

static void RenderBall(void);
static void BallLogic(void);
static void MoveBall(float vx, float vy);

static void RenderBricks(void);
static void CollisionBrickBall(void);
static bool IsAllBricksCleared(void);

int main(void)
{
	Run();
}

static void Run(void)
{
	InitWindow(screenWidth, screenHeight, "Arkanoid");
	SetExitKey(0);

	SetTargetFPS(60);
	InitGame();

	while (!WindowShouldClose())
	{
		Loop();
	}
	CloseWindow();
}

static void Loop(void)
{
	Update();
	Draw();
}

static void Draw(void)
{
	BeginDrawing();
		ClearBackground(DARKGRAY);
		RenderGame();
	EndDrawing();
}

static void Update(void)
{
	if (!isGameOver)
	{
		if (IsKeyPressed(KEY_ESCAPE))
			isGamePaused = !isGamePaused;
		if (!isGamePaused)
		{

			PlayerLogic();
			BallLogic();
		}
	}
	else
	{
		if (IsKeyPressed(KEY_SPACE))
			GameReset();
	}
}

static void InitGame(void)
{
	player.size = (Vector2){ 100, 10 };
	player.position = (Vector2){ screenWidth / 2 - player.size.x / 2, screenHeight - 200 };
	player.speed = 500.0f;
	player.life = PLAYER_MAX_LIFE;

	ball.position = (Vector2){ screenWidth / 2, screenHeight / 2 };
	ball.velocity = (Vector2){ 0.0f, BALL_SPEED };
	ball.radius = 10.0f;
	ball.color = RED;
	ball.active = false;

	for (int row = 0; row < LINES_OF_BRICKS; ++row)
	{
		for (int col = 0; col < BRICKS_PER_LINE; ++col)
		{
			brick[row][col].position = (Vector2){ col * brickSize, row * brickSize };
			brick[row][col].color = (Color){ 255 - row * 20, 0 + row * 25, 0 + row * 15, 255 };
			brick[row][col].active = true;
		}
	}
}

void RenderGame(void)
{
	RenderPlayer();
	RenderBall();
	RenderBricks();

	if (isGamePaused)
	{
		DrawText("GAME PAUSED", screenWidth / 2 - MeasureText("GAME PAUSED", 60) / 2, screenHeight / 2 - 30, 60, YELLOW);
		DrawText("Press ESC to Resume", screenWidth / 2 - MeasureText("Press ESC to Resume", 20) / 2, screenHeight / 2 + 40, 20, LIGHTGRAY);
	}
	if (isGameOver)
	{
		if (IsAllBricksCleared())
		{
			DrawText("YOU WIN!", screenWidth / 2 - MeasureText("YOU WIN!", 60) / 2, screenHeight / 2 - 30, 60, GREEN);
		}
		else
		{
			DrawText("GAME OVER", screenWidth / 2 - MeasureText("GAME OVER", 60) / 2, screenHeight / 2 - 30, 60, RED);
		}
		DrawText("Press SPACE to Restart", screenWidth / 2 - MeasureText("Press SPACE to Restart", 20) / 2, screenHeight / 2 + 40, 20, LIGHTGRAY);
	}

	DrawText(TextFormat("Score: %04i", score), 10, screenHeight - 30, 20, RAYWHITE);
	DrawText(TextFormat("Life: %i", player.life), screenWidth - 100, screenHeight - 30, 20, RAYWHITE);
}

void GameReset(void)
{
	isGameOver = false;
	score = 0;
	InitGame();
}

static void RenderPlayer(void)
{
	DrawRectangleV(player.position, player.size, BLUE);
}

static void MovePlayer(float x)
{
	player.position.x += x * player.speed * GetFrameTime();
}


static void PlayerLogic(void)
{
	int x = 0;
	if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
		--x;
	if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
		++x;
	if (x != 0)
		MovePlayer(x);

	if (player.position.x < 0)
		player.position.x = 0;
	if (player.position.x + player.size.x > screenWidth)
		player.position.x = screenWidth - player.size.x;

	if (player.life <= 0) 
		isGameOver = true;
}

static void RenderBall(void)
{
	DrawCircleV(ball.position, ball.radius, ball.color);
}

static void BallLogic(void)
{
	if (IsKeyPressed(KEY_SPACE))
		ball.active = true;

	if (ball.active)
		MoveBall(ball.velocity.x, ball.velocity.y);
	else
	{
		ball.position.x = player.position.x + player.size.x / 2;
		ball.position.y = player.position.y - player.size.y / 2 - ball.radius;
	}

	if (ball.position.x - ball.radius <= 0 || ball.position.x + ball.radius >= screenWidth)
	{
		ball.velocity.x *= -1;
	}

	if (ball.position.y - ball.radius <= 0)
	{
		ball.velocity.y *= -1;
	}

	if (ball.position.y + ball.radius >= screenHeight)
	{
		--player.life;
		ball.active = false;
		ball.position.x = player.position.x + player.size.x / 2;
		ball.position.y = player.position.y - player.size.y / 2 - ball.radius;
	}

	if (CheckCollisionCircleRec(ball.position, ball.radius,
		(Rectangle) { player.position.x, player.position.y, player.size.x, player.size.y }))
	{
		ball.velocity.x = ((ball.position.x - (player.position.x + player.size.x / 2)) / (player.size.x / 2)) * BALL_SPEED;
		ball.velocity.y *= -1;
		ball.position.y = player.position.y - ball.radius - 1.0f;
	}

	CollisionBrickBall();

	if (IsAllBricksCleared())
	{
		isGameOver = true;
	}
}

static void MoveBall(float vx, float vy)
{
	ball.position.x += vx * GetFrameTime();
	ball.position.y += vy * GetFrameTime();
}

static void RenderBricks(void)
{
	for (int row = 0; row < LINES_OF_BRICKS; ++row)
	{
		for (int col = 0; col < BRICKS_PER_LINE; ++col)
		{
			if (brick[row][col].active)
			{
				DrawRectangleV(brick[row][col].position, (Vector2){ brickSize - 1, brickSize - 1 }, brick[row][col].color);
			}
		}
	}
}

static void CollisionBrickBall()
{
	for (int row = 0; row < LINES_OF_BRICKS; ++row)
	{
		for (int col = 0; col < BRICKS_PER_LINE; ++col)
		{
 			if (brick[row][col].active)
			{
				float rectX = brick[row][col].position.x;
				float rectY = brick[row][col].position.y;
				float rectW = (float)brickSize;
				float rectH = (float)brickSize;

				float closestX = (ball.position.x < rectX) ? rectX : ((ball.position.x > rectX + rectW) ? rectX + rectW : ball.position.x);
				float closestY = (ball.position.y < rectY) ? rectY : ((ball.position.y > rectY + rectH) ? rectY + rectH : ball.position.y);

				float dx = ball.position.x - closestX;
				float dy = ball.position.y - closestY;
				float dist2 = dx * dx + dy * dy;

 				if (dist2 > (ball.radius * ball.radius)) continue;

				score += 100;
				brick[row][col].active = false;

				float halfW = rectW * 0.5f;
				float halfH = rectH * 0.5f;
				float brickCenterX = rectX + halfW;
				float brickCenterY = rectY + halfH;

				float overlapX = (halfW + ball.radius) - fabsf(ball.position.x - brickCenterX);
				float overlapY = (halfH + ball.radius) - fabsf(ball.position.y - brickCenterY);

				const float EPS = 0.5f;

				if (overlapX < overlapY)
				{
					if (ball.position.x < brickCenterX)
					{
						ball.position.x = rectX - ball.radius - EPS;
						ball.velocity.x = -fabsf(ball.velocity.x);
					}
					else
					{
						ball.position.x = rectX + rectW + ball.radius + EPS;
						ball.velocity.x = fabsf(ball.velocity.x);
					}
				}
				else
				{
					if (ball.position.y < brickCenterY)
					{
						ball.position.y = rectY - ball.radius - EPS;
						ball.velocity.y = -fabsf(ball.velocity.y);
					}
					else
					{
						ball.position.y = rectY + rectH + ball.radius + EPS;
						ball.velocity.y = fabsf(ball.velocity.y);
					}
				}
			}
		}
	}
}

static bool IsAllBricksCleared(void)
{
    for (int row = 0; row < LINES_OF_BRICKS; ++row)
    {
        for (int col = 0; col < BRICKS_PER_LINE; ++col)
        {
            if (brick[row][col].active)
                return false;
        }
    }
    return true;
}