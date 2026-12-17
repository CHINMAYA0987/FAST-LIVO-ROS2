#ifndef PCD_WRITER_H
#define PCD_WRITER_H

// Minimal binary PCD writer. Avoids linking libpcl_io, which drags in VTK and a GUI
// stack. Output is byte-compatible with pcl::PCDWriter::writeBinary.

#include <pcl/common/io.h>
#include <pcl/point_cloud.h>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

template <typename PointT>
bool writeBinaryPcd(const std::string &path, const pcl::PointCloud<PointT> &cloud)
{
  std::vector<pcl::PCLPointField> fields;
  for (const auto &f : pcl::getFields<PointT>())
    if (f.name != "_") fields.push_back(f);  // "_" marks padding

  std::ostringstream names, sizes, types, counts;
  for (const auto &f : fields)
  {
    names << ' ' << f.name;
    sizes << ' ' << pcl::getFieldSize(f.datatype);
    types << ' ' << pcl::getFieldType(f.datatype);
    counts << ' ' << (f.count > 0 ? f.count : 1);
  }

  const bool organized = static_cast<std::size_t>(cloud.width) * cloud.height == cloud.size();
  std::ofstream out(path, std::ios::binary);
  out << "# .PCD v0.7 - Point Cloud Data file format\nVERSION 0.7\n"
      << "FIELDS" << names.str() << "\nSIZE" << sizes.str() << "\nTYPE" << types.str()
      << "\nCOUNT" << counts.str() << "\nWIDTH " << (organized ? cloud.width : cloud.size())
      << "\nHEIGHT " << (organized ? cloud.height : 1) << "\nVIEWPOINT 0 0 0 1 0 0 0"
      << "\nPOINTS " << cloud.size() << "\nDATA binary\n";

  for (const auto &p : cloud.points)
    for (const auto &f : fields)
      out.write(reinterpret_cast<const char *>(&p) + f.offset,
                pcl::getFieldSize(f.datatype) * (f.count > 0 ? f.count : 1));
  return out.good();
}

#endif  // PCD_WRITER_H
