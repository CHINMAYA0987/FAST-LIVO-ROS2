#include <gtest/gtest.h>

#include <pcl/io/pcd_io.h>
#include <pcl/point_types.h>
#include <utils/pcd_writer.h>

#include <cstdio>
#include <string>

template <typename PointT>
pcl::PointCloud<PointT> roundTrip(const pcl::PointCloud<PointT> &in)
{
  const std::string path = ::testing::TempDir() + "pcd_writer_test.pcd";
  EXPECT_TRUE(writeBinaryPcd(path, in));
  pcl::PointCloud<PointT> out;
  EXPECT_EQ(pcl::io::loadPCDFile(path, out), 0);
  std::remove(path.c_str());
  return out;
}

TEST(PcdWriter, XYZRGBReadableByPcl)
{
  pcl::PointCloud<pcl::PointXYZRGB> cloud;
  for (int i = 0; i < 50; ++i)
  {
    pcl::PointXYZRGB p(static_cast<uint8_t>(i), 2 * i, 255 - i);
    p.x = 0.1f * i; p.y = -0.2f * i; p.z = 3.0f;
    cloud.push_back(p);
  }
  const auto out = roundTrip(cloud);
  ASSERT_EQ(out.size(), cloud.size());
  for (std::size_t i = 0; i < cloud.size(); ++i)
  {
    EXPECT_FLOAT_EQ(out[i].x, cloud[i].x);
    EXPECT_FLOAT_EQ(out[i].y, cloud[i].y);
    EXPECT_EQ(out[i].rgba, cloud[i].rgba);
  }
}

TEST(PcdWriter, XYZINormalReadableByPcl)
{
  pcl::PointCloud<pcl::PointXYZINormal> cloud;
  for (int i = 0; i < 20; ++i)
  {
    pcl::PointXYZINormal p;
    p.x = i; p.y = i + 1; p.z = i + 2; p.intensity = 0.5f * i;
    p.normal_x = 1; p.normal_y = 0; p.normal_z = 0; p.curvature = 0.25f;
    cloud.push_back(p);
  }
  const auto out = roundTrip(cloud);
  ASSERT_EQ(out.size(), cloud.size());
  EXPECT_EQ(out.width, cloud.size());
  EXPECT_EQ(out.height, 1u);
  EXPECT_FLOAT_EQ(out[7].intensity, 3.5f);
  EXPECT_FLOAT_EQ(out[7].curvature, 0.25f);
  EXPECT_FLOAT_EQ(out[19].z, 21.0f);
}
