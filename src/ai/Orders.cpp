#include "gameplay/Game.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace kingdom {
namespace {

float distance(Cell a, Cell b) {
    return std::hypot(static_cast<float>(a.x - b.x), static_cast<float>(a.y - b.y));
}

bool centered(const Unit &u, Cell c) { return u.x == c.x + 0.5f && u.y == c.y + 0.5f; }

} // namespace

bool Game::detects(const Unit &observer, const Unit &target) const {
    return world.visible(observer.cell(), target.cell(), observer.xAttack, target.reveal > 0);
}

bool Game::seen(Cell cell) const {
    if (world.visible(world.keep, cell, keepSight_)) return true;
    for (const auto &u : units)
        if (!u.enemy && u.hp > 0 && world.visible(u.cell(), cell, u.xAttack)) return true;
    return false;
}

bool Game::seen(const Unit &target) const {
    if (!target.enemy || world.visible(world.keep, target.cell(), keepSight_, target.reveal > 0))
        return true;
    for (const auto &u : units)
        if (!u.enemy && u.hp > 0 && detects(u, target)) return true;
    return false;
}

bool Game::command(int id, Order order, std::optional<Cell> move, int target) {
    Unit *u = find(id);
    if (!u || u->hp <= 0 || u->enemy || defeat || victory) return false;
    if (target != -1) {
        const Unit *foe = find(target);
        if (order != Order::Attack || !foe || !foe->enemy || foe->hp <= 0 ||
            world.forbidden(foe->cell()) || !seen(*foe))
            return false;
        // A distant explicit target issues a march to its last visible position first.
        move = detects(*u, *foe) ? std::optional<Cell>{} : foe->cell();
    }
    std::vector<Cell> path;
    if (move) {
        if (!world.passable(*move)) return false;
        path = world.path(u->cell(), *move);
        if (*move != u->cell() && path.empty()) return false;
    }
    // Commit only after the entire order has been validated.
    u->order = order;
    u->target = target;
    u->priority = target != -1;
    u->retaliating = u->mining = false;
    u->home = u->anchor = move.value_or(u->cell());
    u->path = std::move(path);
    u->destination = move;
    u->mine.reset();
    if (order == Order::Gather && move &&
        std::find(world.mines.begin(), world.mines.end(), *move) != world.mines.end())
        u->mine = move;
    return true;
}

bool Game::route(Unit &u, Cell goal, bool chasing) {
    if (!u.path.empty() && u.path.back() == goal) return true;
    if (u.cell() == goal) {
        u.path.clear();
        if (!centered(u, goal)) u.path.push_back(goal);
        return true;
    }
    u.path = world.path(u.cell(), goal, u.enemy, chasing ? std::optional<Cell>(u.anchor) : std::nullopt,
                        u.leash);
    return !u.path.empty();
}

void Game::advance(Unit &u) {
    if (u.path.empty()) return;
    const auto next = u.path.front();
    const float dx = next.x + 0.5f - u.x;
    const float dy = next.y + 0.5f - u.y;
    const float d = std::hypot(dx, dy);
    const float step = u.speed * world.speed(next) * tickSeconds;
    if (step >= d) {
        u.x = next.x + 0.5f;
        u.y = next.y + 0.5f;
        u.path.erase(u.path.begin());
    } else {
        u.x += step * dx / d;
        u.y += step * dy / d;
    }
}

int Game::acquire(const Unit &u) const {
    const auto center = u.cell();
    const int r = static_cast<int>(std::ceil(u.xAttack));
    float best = std::numeric_limits<float>::infinity();
    int target = -1;
    for (int y = std::max(0, center.y - r); y <= std::min(world.height - 1, center.y + r); ++y) {
        for (int x = std::max(0, center.x - r); x <= std::min(world.width - 1, center.x + r); ++x) {
            for (const int index : buckets_[y * world.width + x]) {
                const Unit &v = units[index];
                if (v.hp <= 0 || v.enemy == u.enemy || world.forbidden(v.cell())) continue;
                const float d = std::hypot(v.x - u.x, v.y - u.y);
                if (d >= best || !detects(u, v)) continue;
                if (!u.enemy && distance(u.home, v.cell()) > u.leash) continue;
                best = d;
                target = v.id;
            }
        }
    }
    return target;
}

void Game::gather(Unit &u) {
    if (!u.mine) {
        float closest = std::numeric_limits<float>::infinity();
        bool unsafe = true;
        for (Cell c : world.mines) {
            const float d = distance(u.home, c);
            if (d > u.xGather) continue;
            const bool contested = std::any_of(units.begin(), units.end(), [&](const Unit &v) {
                return v.enemy && v.hp > 0 && distance(c, v.cell()) <= v.range && seen(v);
            });
            if ((contested && !unsafe) || (contested == unsafe && d >= closest)) continue;
            u.mine = c;
            closest = d;
            unsafe = contested;
        }
    }
    u.mining = false;
    if (!u.mine || !route(u, *u.mine)) return;
    advance(u);
    u.mining = centered(u, *u.mine);
}

void Game::update(Unit &u) {
    // An explicit move takes precedence over autonomous searches but not retaliation.
    if (u.destination && !u.retaliating) {
        const Unit *priority = u.priority ? find(u.target) : nullptr;
        if (priority && detects(u, *priority)) {
            u.home = u.anchor = u.cell();
            u.path.clear();
        } else {
            route(u, *u.destination);
            advance(u);
            if (!centered(u, *u.destination)) return;
        }
        u.destination.reset();
    }

    if (u.order == Order::Attack && u.target < 0) {
        u.target = acquire(u);
        if (u.target >= 0) {
            u.anchor = u.enemy ? u.cell() : u.home;
            u.path.clear();
        }
    }
    if (u.target >= 0) {
        Unit *v = find(u.target);
        if (v && v->hp > 0 && v->enemy != u.enemy && !world.forbidden(v->cell()) &&
            distance(u.anchor, v->cell()) <= u.leash && detects(u, *v)) {
            if (std::hypot(u.x - v->x, u.y - v->y) <= u.range && attack(u, v)) {
                u.path.clear();
                return;
            }
            if (route(u, v->cell(), true)) {
                advance(u);
                return;
            }
        }
        u.target = -1;
        u.retaliating = u.priority = false;
        u.anchor = u.home;
        u.path.clear();
        if (u.destination) return;
    }

    if (u.enemy) {
        const Cell keep = world.keep;
        if (std::hypot(u.x - keep.x - 0.5f, u.y - keep.y - 0.5f) <= u.range &&
            world.visible(u.cell(), keep, u.xAttack) && attack(u, nullptr)) {
            u.path.clear();
            return;
        }
        const Cell front{keep.x + 1, keep.y}, flank{keep.x, keep.y - 1};
        route(u, u.id % 2 == 0 ? front : flank);
        advance(u);
    } else if (u.order == Order::Gather) {
        gather(u);
    } else {
        route(u, u.home);
        advance(u);
    }
}

} // namespace kingdom
