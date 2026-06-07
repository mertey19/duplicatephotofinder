#include "DuplicateDetector.h"
#include "ImageHash.h"

#include <QHash>

#include <algorithm>
#include <numeric>
#include <vector>

// ---------------------------------------------------------------------------
// DuplicateGroup
// ---------------------------------------------------------------------------
qint64 DuplicateGroup::wastedBytes() const
{
    if (images.isEmpty())
        return 0;

    qint64 total = 0;
    for (const ImageInfo& img : images)
        total += img.fileSize;

    const qint64 keepSize = images.at(bestIndex).fileSize;
    return total - keepSize;
}

namespace {

// Ranking predicate: returns true if `a` is a better candidate to keep than `b`.
bool isBetterToKeep(const ImageInfo& a, const ImageInfo& b)
{
    if (a.pixelCount() != b.pixelCount())
        return a.pixelCount() > b.pixelCount();   // higher resolution wins
    if (a.fileSize != b.fileSize)
        return a.fileSize > b.fileSize;           // then larger file
    return a.modified > b.modified;               // then newest
}

// Minimal union-find (disjoint set) used to cluster visually similar images.
class UnionFind {
public:
    explicit UnionFind(int n) : m_parent(n), m_rank(n, 0)
    {
        std::iota(m_parent.begin(), m_parent.end(), 0);
    }

    int find(int x)
    {
        while (m_parent[x] != x) {
            m_parent[x] = m_parent[m_parent[x]]; // path compression
            x = m_parent[x];
        }
        return x;
    }

    void unite(int a, int b)
    {
        a = find(a);
        b = find(b);
        if (a == b)
            return;
        if (m_rank[a] < m_rank[b])
            std::swap(a, b);
        m_parent[b] = a;
        if (m_rank[a] == m_rank[b])
            ++m_rank[a];
    }

private:
    std::vector<int> m_parent;
    std::vector<int> m_rank;
};

// Build a finished group from a list of member images: sort best-first and
// flag whether every member is byte-identical.
DuplicateGroup makeGroup(QVector<ImageInfo> members)
{
    std::sort(members.begin(), members.end(), isBetterToKeep);

    DuplicateGroup group;
    group.images = std::move(members);
    group.bestIndex = 0; // sorted best-first

    group.exact = true;
    const QString& firstHash = group.images.first().sha256;
    for (const ImageInfo& img : group.images) {
        if (img.sha256 != firstHash) {
            group.exact = false;
            break;
        }
    }
    return group;
}

QVector<DuplicateGroup> detectExact(const QVector<ImageInfo>& images)
{
    QHash<QString, QVector<ImageInfo>> byHash;
    byHash.reserve(images.size());
    for (const ImageInfo& img : images) {
        if (img.valid)
            byHash[img.sha256].push_back(img);
    }

    QVector<DuplicateGroup> groups;
    for (auto it = byHash.constBegin(); it != byHash.constEnd(); ++it) {
        if (it.value().size() >= 2)
            groups.push_back(makeGroup(it.value()));
    }
    return groups;
}

QVector<DuplicateGroup> detectVisual(const QVector<ImageInfo>& images, int threshold)
{
    const int n = images.size();
    UnionFind uf(n);

    // O(n^2) pairwise comparison. The work per pair is a single XOR + popcount,
    // which is extremely cheap, so this comfortably handles thousands of images.
    for (int i = 0; i < n; ++i) {
        if (!images[i].valid)
            continue;
        for (int j = i + 1; j < n; ++j) {
            if (!images[j].valid)
                continue;
            if (ImageHash::hammingDistance(images[i].pHash, images[j].pHash) <= threshold)
                uf.unite(i, j);
        }
    }

    // Collect connected components of size >= 2.
    QHash<int, QVector<ImageInfo>> components;
    for (int i = 0; i < n; ++i) {
        if (images[i].valid)
            components[uf.find(i)].push_back(images[i]);
    }

    QVector<DuplicateGroup> groups;
    for (auto it = components.constBegin(); it != components.constEnd(); ++it) {
        if (it.value().size() >= 2)
            groups.push_back(makeGroup(it.value()));
    }
    return groups;
}

} // namespace

namespace DuplicateDetector {

int chooseBest(const QVector<ImageInfo>& images)
{
    if (images.isEmpty())
        return 0;

    int best = 0;
    for (int i = 1; i < images.size(); ++i) {
        if (isBetterToKeep(images[i], images[best]))
            best = i;
    }
    return best;
}

QVector<DuplicateGroup> detect(const QVector<ImageInfo>& images,
                               DetectionMode mode, int threshold)
{
    QVector<DuplicateGroup> groups = (mode == DetectionMode::ExactDuplicates)
        ? detectExact(images)
        : detectVisual(images, threshold);

    // Show the biggest groups (most reclaimable space) first.
    std::sort(groups.begin(), groups.end(),
              [](const DuplicateGroup& a, const DuplicateGroup& b) {
                  return a.wastedBytes() > b.wastedBytes();
              });
    return groups;
}

ScanStats summarize(const QVector<DuplicateGroup>& groups,
                    int totalFound, int totalScanned, int unreadable)
{
    ScanStats stats;
    stats.totalImagesFound = totalFound;
    stats.totalScanned = totalScanned;
    stats.unreadable = unreadable;
    stats.groupCount = groups.size();

    for (const DuplicateGroup& group : groups) {
        stats.duplicateFiles += group.images.size() - 1;
        stats.potentialSpaceSaved += group.wastedBytes();
    }
    return stats;
}

} // namespace DuplicateDetector
