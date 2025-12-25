#ifndef XML_MANAGER_H
#define XML_MANAGER_H

#include <QString>
#include <QVector>
#include <QStringList>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include "core/models/dog.h"
#include "core/models/owner.h"
#include "core/models/judge.h"
#include "core/models/award.h"
#include "core/database.h"
#include "core/exceptions.h"
#include "logger.h"

struct XmlData {
    std::vector<dog> dogs;
    std::vector<owner> owners;
    std::vector<judge> judges;
    std::vector<award> awards;
    QString exportDate;

    bool isEmpty() const {
        return dogs.empty() && owners.empty() && judges.empty() && awards.empty();
    }

    int totalRecords() const {
        return static_cast<int>(dogs.size() + owners.size() + judges.size() + awards.size());
    }
};

class XmlManager {
public:
    XmlManager();
    ~XmlManager();

    void exportToXml(const QString& fileName,
                     const std::vector<Dog>& dogs,
                     const std::vector<Owner>& owners,
                     const std::vector<Judge>& judges,
                     const std::vector<Award>& awards);

    XmlData importFromXml(const QString& fileName);

    int importToDatabase(const QString& fileName, Database* database, bool clearExisting = false);

//    bool validateXmlFile(const QString& fileName);

    XmlData getXmlStats(const QString& fileName);

private:
    void writeDog(QXmlStreamWriter& xml, const Dog& dog);
    void writeOwner(QXmlStreamWriter& xml, const Owner& owner);
    void writeJudge(QXmlStreamWriter& xml, const Judge& judge);
    void writeAward(QXmlStreamWriter& xml, const Award& award);

    Dog parseDog(QXmlStreamReader& xml);
    Owner parseOwner(QXmlStreamReader& xml);
    Judge parseJudge(QXmlStreamReader& xml);
    Award parseAward(QXmlStreamReader& xml);
};

#endif // XML_MANAGER_H