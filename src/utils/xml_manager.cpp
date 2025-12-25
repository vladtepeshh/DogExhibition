#include "xml_manager.h"
#include <QFile>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QDate>
#include <QFileInfo>

XmlManager::XmlManager() {
    LOG_DEBUG("XmlManager created");
}

XmlManager::~XmlManager() {
    LOG_DEBUG("XmlManager destroyed");
}

void XmlManager::exportToXml(const QString& fileName,
                             const std::vector<Dog>& dogs,
                             const std::vector<Owner>& owners,
                             const std::vector<Judge>& judges,
                             const std::vector<Award>& awards) {
    LOG_INFO("Exporting data to XML: {}", fileName.toStdString());

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice:: Text)) {
        LOG_ERROR("Failed to open file for writing: {}", fileName.toStdString());
        throw FileWriteException(fileName.toStdString());
    }

    try {
        QXmlStreamWriter xml(&file);
        xml.setAutoFormatting(true);
        xml.setAutoFormattingIndent(4);

        xml.writeStartDocument();
        xml.writeStartElement("DogExhibition");
        xml.writeAttribute("exportDate", QDate::currentDate().toString("yyyy-MM-dd"));
        xml.writeAttribute("version", "1.0");

        // Dogs
        xml.writeStartElement("Dogs");
        xml.writeAttribute("count", QString::number(dogs.size()));
        for (const auto& dog : dogs) {
            writeDog(xml, dog);
        }
        xml.writeEndElement(); // Dogs

        // Owners
        xml.writeStartElement("Owners");
        xml.writeAttribute("count", QString::number(owners.size()));
        for (const auto& owner : owners) {
            writeOwner(xml, owner);
        }
        xml.writeEndElement(); // Owners

        // Judges
        xml.writeStartElement("Judges");
        xml.writeAttribute("count", QString::number(judges. size()));
        for (const auto& judge : judges) {
            writeJudge(xml, judge);
        }
        xml. writeEndElement(); // Judges

        // Awards
        xml.writeStartElement("Awards");
        xml.writeAttribute("count", QString:: number(awards.size()));
        for (const auto& award : awards) {
            writeAward(xml, award);
        }
        xml.writeEndElement(); // Awards

        xml.writeEndElement(); // DogExhibition
        xml.writeEndDocument();

        file.close();

        LOG_INFO("Successfully exported {} dogs, {} owners, {} judges, {} awards to XML",
                 dogs.size(), owners.size(), judges.size(), awards.size());

    } catch (const std::exception& e) {
        file.close();
        LOG_ERROR("Error during XML export: {}", e.what());
        throw XmlException(std::string("Export failed: ") + e.what());
    }
}

XmlData XmlManager::importFromXml(const QString& fileName) {
    LOG_INFO("Importing data from XML: {}", fileName.toStdString());

    QFileInfo fileInfo(fileName);
    if (!fileInfo.exists()) {
        LOG_ERROR("XML file not found: {}", fileName.toStdString());
        throw FileNotFoundException(fileName.toStdString());
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice:: Text)) {
        LOG_ERROR("Failed to open XML file: {}", fileName.toStdString());
        throw FileException("Cannot open file for reading", fileName.toStdString());
    }

    XmlData data;
    QXmlStreamReader xml(&file);

    try {
        while (!xml.atEnd() && !xml.hasError()) {
            QXmlStreamReader::TokenType token = xml.readNext();

            if (token == QXmlStreamReader::StartElement) {
                QString elementName = xml.name().toString();

                if (elementName == "DogExhibition") {
                    data.exportDate = xml.attributes().value("exportDate").toString();
                }
                else if (elementName == "dog") {
                    data.dogs.push_back(parseDog(xml));
                }
                else if (elementName == "owner") {
                    data.owners.push_back(parseOwner(xml));
                }
                else if (elementName == "judge") {
                    data.judges.push_back(parseJudge(xml));
                }
                else if (elementName == "award") {
                    data. awards.push_back(parseAward(xml));
                }
            }
        }

        if (xml.hasError()) {
            throw XmlParseException(xml.errorString().toStdString());
        }

        file.close();

        LOG_INFO("Successfully imported {} dogs, {} owners, {} judges, {} awards from XML",
                 data. dogs.size(), data.owners.size(), data.judges.size(), data.awards.size());

        return data;

    } catch (const XmlException&) {
        file.close();
        throw;
    } catch (const std::exception& e) {
        file.close();
        LOG_ERROR("Error during XML import: {}", e.what());
        throw XmlParseException(e.what());
    }
}

int XmlManager::importToDatabase(const QString& fileName, Database* database, bool clearExisting) {
    Q_UNUSED(clearExisting)
    LOG_INFO("Importing XML data to database: {}", fileName.toStdString());

    if (! database || ! database->isConnected()) {
        throw DatabaseConnectionException();
    }

    XmlData data = importFromXml(fileName);

    if (data.isEmpty()) {
        LOG_WARN("XML file is empty, nothing to import");
        return 0;
    }

    int importedCount = 0;

    try {
        // Импорт владельцев
        for (const auto& owner : data.owners) {
            try {
                database->addOwner(owner. firstName, owner.lastName, owner.phone, owner.address);
                importedCount++;
                LOG_DEBUG("Imported owner: {} {}", owner.firstName, owner.lastName);
            } catch (const std::exception& e) {
                LOG_WARN("Failed to import owner {} {}: {}",
                         owner.firstName, owner.lastName, e.what());
            }
        }

        // Импорт судей
        for (const auto& judge : data.judges) {
            try {
                database->addJudge(judge.firstName, judge.lastName,
                                   judge.phone, judge.specializations);
                importedCount++;
                LOG_DEBUG("Imported judge: {} {}", judge.firstName, judge.lastName);
            } catch (const std::exception& e) {
                LOG_WARN("Failed to import judge {} {}: {}",
                         judge.firstName, judge.lastName, e.what());
            }
        }

        // Импорт собак
        for (const auto& dog : data.dogs) {
            try {
                database->addDog(dog.name, dog.breed, dog.ownerId);
                importedCount++;
                LOG_DEBUG("Imported dog: {}", dog.name);
            } catch (const std::exception& e) {
                LOG_WARN("Failed to import dog {}: {}", dog.name, e.what());
            }
        }

        // Импорт наград
        for (const auto& award : data.awards) {
            try {
                database->addAward(award.name, award.date, award.judgeId, award.dogId);
                importedCount++;
                LOG_DEBUG("Imported award: {}", award.name);
            } catch (const std::exception& e) {
                LOG_WARN("Failed to import award {}: {}", award.name, e.what());
            }
        }

        LOG_INFO("Successfully imported {} records to database", importedCount);
        return importedCount;

    } catch (const std::exception& e) {
        LOG_ERROR("Database import failed: {}", e.what());
        throw DatabaseException(std::string("Import failed: ") + e.what());
    }
}

bool XmlManager:: validateXmlFile(const QString& fileName) {
    try {
        QFile file(fileName);
        if (!file.open(QIODevice:: ReadOnly | QIODevice::Text)) {
            return false;
        }

        QXmlStreamReader xml(&file);

        while (!xml.atEnd()) {
            xml.readNext();
        }

        bool valid = ! xml.hasError();
        file.close();

        return valid;
    } catch (...) {
        return false;
    }
}

XmlData XmlManager::getXmlStats(const QString& fileName) {
    return importFromXml(fileName);
}

// ==================== Private write methods ====================

void XmlManager::writeDog(QXmlStreamWriter& xml, const Dog& dog) {
    xml.writeStartElement("dog");
    xml.writeTextElement("Id", QString::number(dog.id));
    xml.writeTextElement("Name", QString::fromStdString(dog. name));
    xml.writeTextElement("Breed", QString::fromStdString(dog.breed));
    xml.writeTextElement("OwnerId", QString::number(dog.ownerId));
    xml.writeTextElement("OwnerName", QString::fromStdString(dog.ownerName));
    xml.writeTextElement("AwardsCount", QString::number(dog.awards.size()));
    xml.writeEndElement();
}

void XmlManager:: writeOwner(QXmlStreamWriter& xml, const Owner& owner) {
    xml.writeStartElement("owner");
    xml.writeTextElement("Id", QString:: number(owner.id));
    xml.writeTextElement("FirstName", QString::fromStdString(owner.firstName));
    xml.writeTextElement("LastName", QString::fromStdString(owner. lastName));
    xml.writeTextElement("Phone", QString::fromStdString(owner.phone));
    xml.writeTextElement("Address", QString::fromStdString(owner.address));
    xml.writeEndElement();
}

void XmlManager::writeJudge(QXmlStreamWriter& xml, const Judge& judge) {
    xml.writeStartElement("judge");
    xml.writeTextElement("Id", QString::number(judge.id));
    xml.writeTextElement("FirstName", QString:: fromStdString(judge.firstName));
    xml.writeTextElement("LastName", QString::fromStdString(judge.lastName));
    xml.writeTextElement("Phone", QString::fromStdString(judge.phone));

    xml.writeStartElement("Specializations");
    for (const auto& spec : judge.specializations) {
        xml.writeTextElement("Specialization", QString::fromStdString(spec));
    }
    xml.writeEndElement(); // Specializations

    xml.writeEndElement(); // judge
}

void XmlManager::writeAward(QXmlStreamWriter& xml, const Award& award) {
    xml.writeStartElement("award");
    xml.writeTextElement("Id", QString::number(award. id));
    xml.writeTextElement("Name", QString::fromStdString(award.name));
    xml.writeTextElement("Date", QString::fromStdString(award.date));
    xml.writeTextElement("JudgeId", QString::number(award.judgeId));
    xml.writeTextElement("JudgeName", QString::fromStdString(award.judgeName));
    xml.writeTextElement("DogId", QString::number(award.dogId));
    xml.writeTextElement("DogName", QString::fromStdString(award.dogName));
    xml.writeTextElement("DogBreed", QString::fromStdString(award.dogBreed));
    xml.writeEndElement();
}

// ==================== Private parse methods ====================

Dog XmlManager::parseDog(QXmlStreamReader& xml) {
    Dog dog;

    while (!(xml.tokenType() == QXmlStreamReader::EndElement && xml.name() == QString("dog"))) {
        if (xml.tokenType() == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString();
            xml.readNext();

            if (xml.tokenType() == QXmlStreamReader::Characters) {
                QString value = xml.text().toString();

                if (name == "Id") dog.id = value.toInt();
                else if (name == "Name") dog.name = value.toStdString();
                else if (name == "Breed") dog.breed = value.toStdString();
                else if (name == "OwnerId") dog.ownerId = value.toInt();
                else if (name == "OwnerName") dog.ownerName = value.toStdString();
            }
        }
        xml.readNext();
    }

    return dog;
}

Owner XmlManager::parseOwner(QXmlStreamReader& xml) {
    Owner owner;

    while (!(xml.tokenType() == QXmlStreamReader::EndElement && xml.name() == QString("owner"))) {
        if (xml.tokenType() == QXmlStreamReader::StartElement) {
            QString name = xml. name().toString();
            xml.readNext();

            if (xml.tokenType() == QXmlStreamReader::Characters) {
                QString value = xml.text().toString();

                if (name == "Id") owner.id = value.toInt();
                else if (name == "FirstName") owner.firstName = value. toStdString();
                else if (name == "LastName") owner.lastName = value.toStdString();
                else if (name == "Phone") owner.phone = value.toStdString();
                else if (name == "Address") owner.address = value. toStdString();
            }
        }
        xml.readNext();
    }

    return owner;
}

Judge XmlManager::parseJudge(QXmlStreamReader& xml) {
    Judge judge;

    while (!(xml.tokenType() == QXmlStreamReader::EndElement && xml.name() == QString("judge"))) {
        if (xml.tokenType() == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString();

            if (name == "Specialization") {
                xml.readNext();
                if (xml.tokenType() == QXmlStreamReader::Characters) {
                    judge.specializations.push_back(xml.text().toString().toStdString());
                }
            } else if (name != "Specializations") {
                xml.readNext();
                if (xml.tokenType() == QXmlStreamReader::Characters) {
                    QString value = xml.text().toString();

                    if (name == "Id") judge.id = value.toInt();
                    else if (name == "FirstName") judge.firstName = value. toStdString();
                    else if (name == "LastName") judge.lastName = value.toStdString();
                    else if (name == "Phone") judge.phone = value.toStdString();
                }
            }
        }
        xml.readNext();
    }

    return judge;
}

Award XmlManager::parseAward(QXmlStreamReader& xml) {
    Award award;

    while (!(xml.tokenType() == QXmlStreamReader:: EndElement && xml.name() == QString("award"))) {
        if (xml.tokenType() == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString();
            xml.readNext();

            if (xml.tokenType() == QXmlStreamReader::Characters) {
                QString value = xml. text().toString();

                if (name == "Id") award.id = value.toInt();
                else if (name == "Name") award.name = value. toStdString();
                else if (name == "Date") award.date = value.toStdString();
                else if (name == "JudgeId") award.judgeId = value.toInt();
                else if (name == "JudgeName") award.judgeName = value.toStdString();
                else if (name == "DogId") award.dogId = value.toInt();
                else if (name == "DogName") award.dogName = value.toStdString();
                else if (name == "DogBreed") award.dogBreed = value.toStdString();
            }
        }
        xml.readNext();
    }

    return award;
}