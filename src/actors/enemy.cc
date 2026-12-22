#include "enemy.h"
#include <cmath>
#include <iostream>
#include "player.h"
#include "human.h"
#include "dwarf.h"
#include "elves.h"
#include "orc.h"

using namespace std;

string Enemy::takeDamage(int attack) {
    string info = "PC deals ";
    float A = attack;
    float Defence = 100.0 / (100.0 + Def);
    int damage = ceil(Defence * A);
    HP -= damage;
    info += to_string(damage);
    info += " damge to ";
    info += type;
    info += " (";
    info += to_string(HP);
    info += " HP).";
    if (HP <= 0) {
        info = "PC has slained a ";
        info += type;
        info += ". ";
    }
    return info;
}

string Enemy::beAttacked(Human *player) {
    return takeDamage(player->getAtk());
}

string Enemy::beAttacked(Dwarf *player) {
    return takeDamage(player->getAtk());
}

string Enemy::beAttacked(Elves *player) {
    return takeDamage(player->getAtk());
}

string Enemy::beAttacked(Orc *player) {
    return takeDamage(player->getAtk());
}

float Enemy::dropGold() {
    return Gold;
}

int Enemy::getHP() {
    return HP;
}

int Enemy::getAtk() {
    return Atk;
}

int Enemy::getDef() {
    return Def;
}

char Enemy::get_type() {
    return type;
}

bool Enemy::isDead() {
    return HP <= 0;
}

bool Enemy::isActive() {
    return active;
}

void Enemy::setActice() {
    active = true;
}

void Enemy::clearActice() {
    active = false;
}

void Enemy::setCompass() {
    compass = true;
}

bool Enemy::hasCompass() {
    return compass;
}
