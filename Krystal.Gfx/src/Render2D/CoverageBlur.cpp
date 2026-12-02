#include "Krystal.Gfx/Render2D/CoverageBlur.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace krys::gfx::detail
{
  namespace
  {
    /// @brief The box size SVG's `feGaussianBlur` gives a standard deviation.
    KRYS_NODISCARD uint32 BoxSize(float sigma) noexcept
    {
      return static_cast<uint32>(
        std::floor(sigma * 3.f * std::sqrt(2.f * std::numbers::pi_v<float>) / 4.f + 0.5f));
    }

    /// @brief Averages each value with `left` values before it and `right` after it, those past the ends
    /// being 0.
    void Box(const List<float> &in, List<float> &out, uint32 left, uint32 right) noexcept
    {
      const auto count = static_cast<int64>(in.size());
      const float scale = 1.f / static_cast<float>(left + right + 1u);
      float sum = 0.f;
      for (int64 i = 0; i < static_cast<int64>(right) && i < count; ++i)
      {
        sum += in[static_cast<size_t>(i)];
      }
      for (int64 i = 0; i < count; ++i)
      {
        const int64 entering = i + static_cast<int64>(right);
        const int64 leaving = i - static_cast<int64>(left) - 1;
        if (entering < count)
        {
          sum += in[static_cast<size_t>(entering)];
        }
        if (leaving >= 0)
        {
          sum -= in[static_cast<size_t>(leaving)];
        }
        out[static_cast<size_t>(i)] = sum * scale;
      }
    }

    /// @brief Blurs one line of values in place, which has room for the blur's spread at each end.
    void BlurLine(List<float> &line, List<float> &scratch, float sigma, const List<float> &kernel) noexcept
    {
      scratch.resize(line.size());
      if (sigma < BoxBlurSigma)
      {
        const auto radius = static_cast<int64>(kernel.size() / 2u);
        const auto count = static_cast<int64>(line.size());
        for (int64 i = 0; i < count; ++i)
        {
          float sum = 0.f;
          for (int64 k = -radius; k <= radius; ++k)
          {
            const int64 j = i + k;
            if (j >= 0 && j < count)
            {
              sum += line[static_cast<size_t>(j)] * kernel[static_cast<size_t>(k + radius)];
            }
          }
          scratch[static_cast<size_t>(i)] = sum;
        }
        line.swap(scratch);
        return;
      }

      // An odd size is three centred boxes; an even one is a box to the left, one to the right and one a
      // pixel wider, centred.
      const uint32 size = BoxSize(sigma);
      if (size % 2u == 1u)
      {
        const uint32 half = size / 2u;
        Box(line, scratch, half, half);
        Box(scratch, line, half, half);
        Box(line, scratch, half, half);
      }
      else
      {
        const uint32 half = size / 2u;
        Box(line, scratch, half, half - 1u);
        Box(scratch, line, half - 1u, half);
        Box(line, scratch, half, half);
      }
      line.swap(scratch);
    }

    /// @brief For a blur below `BoxBlurSigma`, each pixel's weight: the Gaussian's mass over the pixel, not
    /// its value at the centre, which is exact for even coverage; empty for box blurs.
    KRYS_NODISCARD List<float> GaussianKernel(float sigma, uint32 extent) noexcept
    {
      List<float> kernel;
      if (extent == 0u || sigma >= BoxBlurSigma)
      {
        return kernel;
      }
      kernel.resize(2u * extent + 1u);
      const float k = 1.f / (sigma * std::numbers::sqrt2_v<float>);
      float total = 0.f;
      for (uint32 i = 0u; i < kernel.size(); ++i)
      {
        const float x = static_cast<float>(i) - static_cast<float>(extent);
        kernel[i] = 0.5f * (std::erf((x + 0.5f) * k) - std::erf((x - 0.5f) * k));
        total += kernel[i];
      }
      for (auto &weight : kernel)
      {
        weight /= total;
      }
      return kernel;
    }
  }

  uint32 BlurExtent(float sigma) noexcept
  {
    if (!(sigma > 0.f) || !std::isfinite(sigma))
    {
      return 0u;
    }
    if (sigma < BoxBlurSigma)
    {
      return static_cast<uint32>(std::ceil(3.f * sigma));
    }
    return 3u * (BoxSize(sigma) / 2u);
  }

  Array<float, 2> ValidBlur(Array<float, 2> sigma) noexcept
  {
    for (auto &deviation : sigma)
    {
      deviation = deviation > 0.f && std::isfinite(deviation) ? deviation : 0.f;
    }
    return sigma;
  }

  CoverageMask BlurCoverage(const CoverageMask &mask, Array<float, 2> sigma) noexcept
  {
    const uint32 extentX = BlurExtent(sigma[0]);
    const uint32 extentY = BlurExtent(sigma[1]);
    if ((extentX == 0u && extentY == 0u) || mask.Bounds.IsEmpty())
    {
      return mask;
    }
    const auto kernelX = GaussianKernel(sigma[0], extentX);
    const auto kernelY = GaussianKernel(sigma[1], extentY);

    const uint32 maskWidth = static_cast<uint32>(mask.Bounds.Width());
    const uint32 maskHeight = static_cast<uint32>(mask.Bounds.Height());
    const uint32 width = maskWidth + 2u * extentX;
    const uint32 height = maskHeight + 2u * extentY;
    List<float> values(static_cast<size_t>(width) * height, 0.f);
    for (uint32 y = 0u; y < maskHeight; ++y)
    {
      for (uint32 x = 0u; x < maskWidth; ++x)
      {
        values[static_cast<size_t>(y + extentY) * width + x + extentX] =
          static_cast<float>(mask.Coverage[static_cast<size_t>(y) * maskWidth + x]) / 255.f;
      }
    }

    // Rows, then columns: a Gaussian is separable, and so is each box; an axis without a blur is left as it
    // is.
    List<float> line;
    List<float> scratch;
    if (extentX > 0u)
    {
      for (uint32 y = extentY; y < extentY + maskHeight; ++y)
      {
        line.assign(values.begin() + static_cast<int64>(y) * width,
                    values.begin() + static_cast<int64>(y + 1u) * width);
        BlurLine(line, scratch, sigma[0], kernelX);
        std::copy(line.begin(), line.end(), values.begin() + static_cast<int64>(y) * width);
      }
    }
    if (extentY > 0u)
    {
      for (uint32 x = 0u; x < width; ++x)
      {
        line.resize(height);
        for (uint32 y = 0u; y < height; ++y)
        {
          line[y] = values[static_cast<size_t>(y) * width + x];
        }
        BlurLine(line, scratch, sigma[1], kernelY);
        for (uint32 y = 0u; y < height; ++y)
        {
          values[static_cast<size_t>(y) * width + x] = line[y];
        }
      }
    }

    CoverageMask blurred {.Bounds = {mask.Bounds.X() - static_cast<int32>(extentX),
                                     mask.Bounds.Y() - static_cast<int32>(extentY), static_cast<int32>(width),
                                     static_cast<int32>(height)},
                          .Coverage = {}};
    blurred.Coverage.resize(values.size());
    for (size_t i = 0u; i < values.size(); ++i)
    {
      // NOLINTNEXTLINE(bugprone-incorrect-roundings): never negative.
      blurred.Coverage[i] = static_cast<uint8>(std::clamp(values[i], 0.f, 1.f) * 255.f + 0.5f);
    }
    return blurred;
  }
}
