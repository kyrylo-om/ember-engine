module ember.render;

import std;

namespace ember::render
{

void ShapeQueue::add(const Shape& shape)
{
    m_shapes.push_back(shape);
}

std::span<const Shape> ShapeQueue::shapes() const
{
    return m_shapes;
}

void ShapeQueue::clear()
{
    m_shapes.clear();
}

} // namespace ember::render
