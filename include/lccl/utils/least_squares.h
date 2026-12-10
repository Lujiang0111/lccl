#ifndef LCCL_INCLUDE_LCCL_UTILS_LEAST_SQUARES_H_
#define LCCL_INCLUDE_LCCL_UTILS_LEAST_SQUARES_H_

#include <cstdint>
#include "ring_buffer.h"

LCCL_NAMESPACE_BEGIN

// 最小二乘法实现，注意不要整数溢出了
class LeastSquares
{
public:
    struct Point
    {
        int64_t x;
        int64_t y;
    };

public:
    explicit LeastSquares(size_t power) :
        points_(power)
    {

    }

    bool PushBack(int64_t x, int64_t y)
    {
        Point point = { x, y };
        while (!points_.PushBack(point))
        {
            if (!PopFront())
            {
                return false;
            }
        }

        if (1 == points_.Size())
        {
            x0_ = x;
        }

        const int64_t dx = x - x0_;
        sum_dx_ += dx;
        sum_y_ += y;
        sum_dxx_ += dx * dx;
        sum_dxy_ += dx * y;
        return true;
    }

    bool PopFront()
    {
        Point point = points_.Front();
        if (!points_.PopFront())
        {
            return false;
        }

        const int64_t dx = point.x - x0_;
        const int64_t y = point.y;

        sum_dx_ -= dx;
        sum_y_ -= y;
        sum_dxx_ -= dx * dx;
        sum_dxy_ -= dx * y;

        if (!points_.Empty())
        {
            Rebase(points_.Front().x);
        }
        return true;
    }

    // 获取斜率k
    bool Slope(double &k) const
    {
        const size_t n = points_.Size();
        if (n < 2)
        {
            return false;
        }

        const int64_t denom = static_cast<int64_t>(n) * sum_dxx_ - sum_dx_ * sum_dx_;
        if (0 == denom)
        {
            return false;
        }

        const int64_t numer = static_cast<int64_t>(n) * sum_dxy_ - sum_dx_ * sum_y_;
        k = static_cast<double>(numer) / static_cast<double>(denom);
        return true;
    }

    // 计算原始坐标系下的拟合直线y=k*x+b
    bool Compute(double &k, double &b) const
    {
        double b_shifted = 0.0;
        if (!Shift(k, b_shifted))
        {
            return false;
        }
        b = b_shifted - k * static_cast<double>(x0_);
        return true;
    }

    // 预测指定x处的y值
    bool Predict(int64_t x, double &y_pred) const
    {
        double k = 0.0;
        double b_shifted = 0.0;
        if (!Shift(k, b_shifted))
        {
            return false;
        }
        y_pred = k * static_cast<double>(x - x0_) + b_shifted;
        return true;
    }

    size_t Size() const
    {
        return points_.Size();
    }

    bool Empty() const
    {
        return points_.Empty();
    }

    void Clear()
    {
        points_.Clear();
        x0_ = 0;
        sum_dx_ = 0;
        sum_y_ = 0;
        sum_dxx_ = 0;
        sum_dxy_ = 0;
    }

    const RingBuffer<Point> &GetPoints() const
    {
        return points_;
    }

private:
    // 将基准从 x0_ 平移到 new_x0: O(1)
    void Rebase(int64_t new_x0)
    {
        const int64_t delta = new_x0 - x0_;
        if (delta == 0)
        {
            return;
        }

        const int64_t n = static_cast<int64_t>(points_.Size());
        sum_dxx_ = sum_dxx_ - 2 * delta * sum_dx_ + n * delta * delta;
        sum_dxy_ = sum_dxy_ - delta * sum_y_;
        sum_dx_ = sum_dx_ - n * delta;
        x0_ = new_x0;
    }

    // 计算平移坐标系下的 y = k * (x - x0_) + b_shifted
    bool Shift(double &k, double &b_shifted) const
    {
        if (!Slope(k))
        {
            return false;
        }
        const double n = static_cast<double>(points_.Size());
        b_shifted = (static_cast<double>(sum_y_) - k * static_cast<double>(sum_dx_)) / n;
        return true;
    }

private:
    RingBuffer<Point> points_;

    int64_t x0_ = 0;
    int64_t sum_dx_ = 0;
    int64_t sum_y_ = 0;
    int64_t sum_dxx_ = 0;
    int64_t sum_dxy_ = 0;
};

LCCL_NAMESPACE_END

#endif // !LCCL_INCLUDE_LCCL_UTILS_LEAST_SQUARES_H_
