#include <gtest/gtest.h>

#include <Eigen/Geometry>
#include <utils/so3_math.h>
#include <utils/utils.h>

TEST(So3Math, ExpLogRoundTrip)
{
  const Eigen::Vector3d w(0.3, -0.2, 0.5);
  const Eigen::Matrix3d R = Exp(w, 1.0);
  EXPECT_TRUE(R.isUnitary(1e-9));
  EXPECT_NEAR(R.determinant(), 1.0, 1e-9);
  EXPECT_TRUE(Log(R).isApprox(w, 1e-9));
}

TEST(So3Math, ExpMatchesAngleAxis)
{
  const Eigen::Vector3d axis = Eigen::Vector3d(1, 2, 3).normalized();
  const double angle = 0.7;
  const Eigen::Matrix3d expected = Eigen::AngleAxisd(angle, axis).toRotationMatrix();
  EXPECT_TRUE(Exp(axis, angle).isApprox(expected, 1e-9));
  EXPECT_TRUE(Exp(Eigen::Vector3d(Eigen::Vector3d::Zero()), 1.0).isIdentity());
}

TEST(So3Math, RotMtoEulerInvertsRPY)
{
  const double roll = 0.1, pitch = -0.2, yaw = 0.3;
  const Eigen::Matrix3d R = (Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ()) *
                             Eigen::AngleAxisd(pitch, Eigen::Vector3d::UnitY()) *
                             Eigen::AngleAxisd(roll, Eigen::Vector3d::UnitX()))
                                .toRotationMatrix();
  EXPECT_TRUE(RotMtoEuler(R).isApprox(Eigen::Vector3d(roll, pitch, yaw), 1e-9));
}

TEST(Utils, StampRoundTrip)
{
  const double t = 1700000000.123456;
  EXPECT_NEAR(stamp2Sec(sec2Stamp(t)), t, 1e-6);
}

TEST(Utils, ConvertToIntVectorSafe)
{
  EXPECT_EQ(convertToIntVectorSafe({1, -2, 3}), (std::vector<int>{1, -2, 3}));
  EXPECT_THROW(convertToIntVectorSafe({int64_t{1} << 40}), std::out_of_range);
}

TEST(Utils, QuaternionFromYaw)
{
  const auto q = tf::createQuaternionMsgFromYaw(M_PI / 2);
  EXPECT_NEAR(q.z, std::sqrt(0.5), 1e-9);
  EXPECT_NEAR(q.w, std::sqrt(0.5), 1e-9);
}
