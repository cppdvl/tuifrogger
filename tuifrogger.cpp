#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#if defined(_WIN32)
#  include <conio.h>
#else
#  include <fcntl.h>
#  include <sys/select.h>
#  include <termios.h>
#  include <unistd.h>
#endif

struct Lane {
  int y;
  float speed;
  bool leftToRight;
  char symbol;
  std::vector<float> cars;
};

struct Frog {
  int x;
  int y;
};

class TerminalInput {
public:
  TerminalInput();
  ~TerminalInput();
  bool poll(char& out);

private:
#if !defined(_WIN32)
  termios original_{};
  bool rawActive_ = false;
#endif
};

TerminalInput::TerminalInput() {
#if defined(_WIN32)
  // Nothing to set up on Windows; _kbhit handles raw mode internally.
#else
  if (tcgetattr(STDIN_FILENO, &original_) == 0) {
    termios raw = original_;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == 0) {
      rawActive_ = true;
    }
  }
#endif
}

TerminalInput::~TerminalInput() {
#if defined(_WIN32)
  // Nothing special to clean up.
#else
  if (rawActive_) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_);
  }
#endif
}

bool TerminalInput::poll(char& out) {
#if defined(_WIN32)
  if (_kbhit()) {
    int code = _getch();
    if (code == 0 || code == 0xE0) {
      _getch(); // discard escape sequences for arrows
      return false;
    }
    out = static_cast<char>(code);
    return true;
  }
  return false;
#else
  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(STDIN_FILENO, &fds);
  timeval timeout{0, 0};
  int ready = select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &timeout);
  if (ready > 0) {
    char c;
    if (read(STDIN_FILENO, &c, 1) == 1) {
      out = c;
      return true;
    }
  }
  return false;
#endif
}

void clearScreen() {
  std::cout << "\x1b[2J\x1b[H";
}

void overlayText(std::string& line, std::string_view text) {
  int start = std::max(0, static_cast<int>(line.size() / 2) - static_cast<int>(text.size() / 2));
  for (size_t i = 0; i < text.size() && start + static_cast<int>(i) < static_cast<int>(line.size()); ++i) {
    line[start + static_cast<int>(i)] = text[i];
  }
}

std::vector<Lane> createLanes(int width) {
  constexpr std::array<int, 5> laneRows = {13, 11, 9, 7, 5};
  constexpr std::array<float, 5> laneSpeeds = {8.0f, 9.2f, 7.5f, 10.6f, 8.7f};
  constexpr std::array<bool, 5> directions = {true, false, true, false, true};
  constexpr std::array<int, 5> carCounts = {4, 4, 3, 5, 4};

  std::vector<Lane> lanes;
  lanes.reserve(laneRows.size());

  for (size_t i = 0; i < laneRows.size(); ++i) {
    Lane lane{};
    lane.y = laneRows[i];
    lane.speed = laneSpeeds[i];
    lane.leftToRight = directions[i];
    lane.symbol = lane.leftToRight ? '>' : '<';
    float spacing = static_cast<float>(width) / static_cast<float>(carCounts[i]);
    lane.cars.reserve(carCounts[i]);
    for (int j = 0; j < carCounts[i]; ++j) {
      float base = spacing * j;
      if (!lane.leftToRight) {
        base = static_cast<float>(width - 1) - base;
      }
      lane.cars.push_back(base);
    }
    lanes.push_back(std::move(lane));
  }

  return lanes;
}

void updateLanes(std::vector<Lane>& lanes, float delta, int width) {
  constexpr float wrapPadding = 4.0f;
  for (auto& lane : lanes) {
    float direction = lane.leftToRight ? 1.0f : -1.0f;
    for (auto& position : lane.cars) {
      position += direction * lane.speed * delta;
      if (lane.leftToRight && position > width + wrapPadding) {
        position -= static_cast<float>(width) + wrapPadding * 2.0f;
      } else if (!lane.leftToRight && position < -wrapPadding) {
        position += static_cast<float>(width) + wrapPadding * 2.0f;
      }
    }
  }
}

bool checkCollision(const Frog& frog, const std::vector<Lane>& lanes) {
  for (const auto& lane : lanes) {
    if (lane.y != frog.y) {
      continue;
    }
    for (const auto& position : lane.cars) {
      if (std::abs(position - frog.x) < 0.8f) {
        return true;
      }
    }
  }
  return false;
}

void renderFrame(int width, int height, const Frog& frog, const std::vector<Lane>& lanes, int lives) {
  std::vector<std::string> screen(height, std::string(width, ' '));
  for (int row = 0; row < height; ++row) {
    if (row == 0) {
      screen[row] = std::string(width, '=');
      overlayText(screen[row], "GOAL");
    } else if (row == 1) {
      screen[row] = std::string(width, '~');
      overlayText(screen[row], "River bank");
    } else if (row >= height - 2) {
      screen[row] = std::string(width, '#');
      overlayText(screen[row], "Start");
    } else {
      screen[row] = std::string(width, '.');
    }
  }

  for (const auto& lane : lanes) {
    screen[lane.y] = std::string(width, '-');
    for (const auto& position : lane.cars) {
      int x = static_cast<int>(std::round(position));
      if (x >= 0 && x < width) {
        screen[lane.y][x] = lane.symbol;
      }
    }
  }

  if (frog.x >= 0 && frog.x < width && frog.y >= 0 && frog.y < height) {
    screen[frog.y][frog.x] = 'F';
  }

  clearScreen();
  for (const auto& line : screen) {
    std::cout << line << '\n';
  }
  std::cout << "Lives: " << lives << "   "
            << "Use WASD or arrows, q to quit. Goal: reach the top row without getting hit.\n";
  std::cout << "Try to time your moves between the traffic bursts.\n";
}

int main() {
  TerminalInput terminal;
  constexpr int width = 40;
  constexpr int height = 17;
  Frog frog{width / 2, height - 1};
  const int startingLives = 3;
  int lives = startingLives;

  auto lanes = createLanes(width);
  renderFrame(width, height, frog, lanes, lives);

  bool won = false;
  bool running = true;
  auto lastTime = std::chrono::steady_clock::now();
  const auto frameTime = std::chrono::milliseconds(75);

  while (running) {
    auto now = std::chrono::steady_clock::now();
    float delta = std::chrono::duration<float>(now - lastTime).count();
    lastTime = now;

    char ch;
    while (terminal.poll(ch)) {
      if (ch == '\x1b') {
        char next = 0;
        if (terminal.poll(next) && next == '[') {
          char arrow = 0;
          if (terminal.poll(arrow)) {
            switch (arrow) {
              case 'A': // up
                frog.y = std::max(0, frog.y - 1);
                break;
              case 'B': // down
                frog.y = std::min(height - 1, frog.y + 1);
                break;
              case 'C': // right
                frog.x = std::min(width - 1, frog.x + 1);
                break;
              case 'D': // left
                frog.x = std::max(0, frog.x - 1);
                break;
              default:
                break;
            }
          }
        }
        continue;
      }

      switch (ch) {
        case 'w':
        case 'W':
          frog.y = std::max(0, frog.y - 1);
          break;
        case 's':
        case 'S':
          frog.y = std::min(height - 1, frog.y + 1);
          break;
        case 'a':
        case 'A':
          frog.x = std::max(0, frog.x - 1);
          break;
        case 'd':
        case 'D':
          frog.x = std::min(width - 1, frog.x + 1);
          break;
        case 'q':
        case 'Q':
          running = false;
          break;
        default:
          break;
      }
    }

    updateLanes(lanes, delta, width);

    if (checkCollision(frog, lanes)) {
      lives -= 1;
      frog = Frog{width / 2, height - 1};
      if (lives <= 0) {
        running = false;
        break;
      }
    }

    if (frog.y == 0) {
      won = true;
      running = false;
    }

    renderFrame(width, height, frog, lanes, lives);
    std::this_thread::sleep_for(frameTime);
  }

  clearScreen();
  std::cout << "Text Frogger session ended.\n";
  if (won) {
    std::cout << "Victory! You guided the frog safely across the road.\n";
  } else if (lives <= 0) {
    std::cout << "You ran out of lives. Try again when ready.\n";
  } else {
    std::cout << "You exited the game. Thanks for playing.\n";
  }
  std::cout << "Press Enter to close.\n";

  return 0;
}
