#ifndef IDENTITY_H
#define IDENTITY_H

#include <stdint.h>

constexpr uint16_t major_version = 0;
constexpr uint16_t minor_version = 1;
constexpr uint16_t patch_version = 0;

#ifdef GIT_DIRTY
constexpr bool identity_version_dirty = (bool)(GIT_DIRTY);
#else
#error "The GIT_DIRTY macro must be defined"
#endif //GIT_DIRTY

#ifdef GIT_COMMIT
constexpr uint32_t identity_version_info_commit_hash = (GIT_COMMIT);
#else
#error "The GIT_COMMIT macro must be defined"
#endif //GIT_COMMIT

/*! \brief Operation status for the module's functions */
enum IdentityReturnCode {
    IDENTITY_RC_OK,   /*!< No error was found*/
    IDENTITY_RC_ERROR /*!< Message could not be sent*/
};

struct IdentityHandler {
    uint32_t last_version_tick;             /*!< Last tick in which a message for pedals version was sent*/
    uint32_t last_version_info_tick;        /*!< Last tick in which a message for pedals version info was sent*/
    uint32_t last_status_tick;              /*!< Last tick in which a message for pedals status was sent*/
    uint32_t last_libcan_version_tick;      /*!< Last tick in which a message for libcan version was sent*/
    uint32_t last_libcan_version_info_tick; /*!< Last tick in which a message for libcan version info was sent*/
};

#endif //IDENTITY_H
