#include "Grants.h"

#include "Plates.h"
#include "Text.h"
#include "Domain.h"

namespace cpms {

AccessGrant::AccessGrant(int id, const std::string& plate, int zoneId, const DateTime& starts,
                         const DateTime& ends, const std::string& status,
                         const std::string& permitClass)
    : id_(id), plate_(normalizePlate(plate)), zoneId_(zoneId), starts_(starts), ends_(ends),
      status_(status), permitClass_(permitClass) {}

std::string AccessGrant::normalizedStatus() const { return toLower(trim(status_)); }

std::string AccessGrant::denialReason(const std::string& plate, int zoneId, const DateTime& at) const {
    if (normalizePlate(plate) != plate_) return Code::NoAuthorization;
    if (zoneId != zoneId_) return Code::WrongZone;
    const std::string byStatus = statusReason();            // virtual: differs per grant type
    if (!byStatus.empty()) return byStatus;
    if (at < starts_) return Code::NotStarted;
    if (ends_ < at) return Code::Expired;
    return "";
}

bool AccessGrant::isValid(const std::string& plate, int zoneId, const DateTime& at) const {
    return denialReason(plate, zoneId, at).empty();
}

std::string DigitalPermit::statusReason() const {
    const std::string s = normalizedStatus();
    if (s == "active") return "";
    if (s == "suspended") return Code::Suspended;
    if (s == "revoked") return Code::Revoked;
    if (s == "expired") return Code::Expired;
    return Code::NotApproved;
}

std::string VisitorAuthorization::statusReason() const {
    const std::string s = normalizedStatus();
    if (s == "approved") return "";
    if (s == "revoked") return Code::Revoked;
    if (s == "expired") return Code::Expired;
    return Code::NotApproved;        // pending, rejected or unknown never grant entry
}

std::string mostRelevantReason(const std::vector<std::string>& reasons) {
    static const char* const priority[] = {Code::AccessibleOnly, Code::Revoked, Code::Suspended,
                                           Code::NotApproved, Code::NotStarted, Code::Expired,
                                           Code::WrongZone};
    for (const char* code : priority) {
        for (std::size_t i = 0; i < reasons.size(); ++i) {
            if (reasons[i] == code) return code;
        }
    }
    return reasons.empty() ? std::string(Code::NoAuthorization) : reasons[0];
}

int StubGrantSource::addPermit(const std::string& plate, int zoneId, const DateTime& starts,
                               const DateTime& ends, const std::string& status,
                               const std::string& permitClass) {
    Record r = {"permit", nextId_++, plate, zoneId, starts, ends, status, permitClass};
    records_.push_back(r);
    return r.id;
}

int StubGrantSource::addVisitorPass(const std::string& plate, int zoneId, const DateTime& starts,
                                    const DateTime& ends, const std::string& status) {
    Record r = {"visitor", nextId_++, plate, zoneId, starts, ends, status, "visitor"};
    records_.push_back(r);
    return r.id;
}

bool StubGrantSource::setStatus(const std::string& kind, int id, const std::string& status) {
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].kind == kind && records_[i].id == id) {
            records_[i].status = status;
            return true;
        }
    }
    return false;
}

std::vector<GrantPtr> StubGrantSource::findByPlate(const std::string& plate) const {
    const std::string wanted = normalizePlate(plate);
    std::vector<GrantPtr> found;
    for (std::size_t i = 0; i < records_.size(); ++i) {
        const Record& r = records_[i];
        if (normalizePlate(r.plate) != wanted) continue;
        if (r.kind == "permit") {
            found.push_back(GrantPtr(new DigitalPermit(r.id, r.plate, r.zoneId, r.starts, r.ends,
                                                       r.status, r.permitClass)));
        } else {
            found.push_back(GrantPtr(new VisitorAuthorization(r.id, r.plate, r.zoneId, r.starts,
                                                              r.ends, r.status)));
        }
    }
    return found;
}

}  // namespace cpms
