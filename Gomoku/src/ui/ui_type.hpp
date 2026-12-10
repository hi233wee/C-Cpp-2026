#pragma once

#include "core/TYPE.hpp"

#include <SFML/Graphics.hpp>


// UI 里用到的 SFML 类型统一在这里起别名
using Color     = sf::Color;
using Vec2i     = sf::Vector2i;
using Vec2u     = sf::Vector2u;
using Vec2f     = sf::Vector2f;
using RectF     = sf::FloatRect;

using Vertex    = sf::Vertex;
using VertexArr = sf::VertexArray;
using Rectangle = sf::RectangleShape;
using Circle    = sf::CircleShape;
using Convex    = sf::ConvexShape;

using Window    = sf::RenderWindow;
using Image     = sf::Image;
using Texture   = sf::Texture;
using Sprite    = sf::Sprite;
using Font      = sf::Font;
using Text      = sf::Text;
using String    = sf::String;
