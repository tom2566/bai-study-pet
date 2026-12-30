#pragma once
// The only release identity source. tools/version.ps1 reads these fields
// to generate the Windows VERSIONINFO and manifest and verify linked PE data.
#define BAI_VERSION_MAJOR 4
#define BAI_VERSION_MINOR 0
#define BAI_VERSION_PATCH 0
#define BAI_VERSION_PREVIEW 28
#define BAI_PRODUCT_NAME L"С�� �� ������������"
#define BAI_RELEASE_LABEL L"��գ����"
#define BAI_ARTIFACT_CHANNEL "Lilt"
#define BAI_STRINGIFY_INNER(v) #v
#define BAI_STRINGIFY(v) BAI_STRINGIFY_INNER(v)
#define BAI_WIDE_INNER(v) L##v
#define BAI_WIDE(v) BAI_WIDE_INNER(v)
#define BAI_WIDE_NUMBER(v) BAI_WIDE(BAI_STRINGIFY(v))
#define BAI_VERSION_DISPLAY BAI_WIDE_NUMBER(BAI_VERSION_MAJOR) L"." BAI_WIDE_NUMBER(BAI_VERSION_MINOR) L" Preview " BAI_WIDE_NUMBER(BAI_VERSION_PREVIEW) L" " BAI_RELEASE_LABEL
