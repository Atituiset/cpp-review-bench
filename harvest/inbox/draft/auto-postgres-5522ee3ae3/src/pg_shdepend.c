// AUTO-DRAFT from postgres/postgres PR #72d05da5902a1bff3fdbe4dd6d9d322ff80d5758
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

							break;
						}
					}
					shdepReassignOwned_Owner(sdepForm, roleid, newrole);
					break;
				case SHARED_DEPENDENCY_INITACL:
/* …（同文件无关代码省略）… */
static void
shdepReassignOwned_Owner(Form_pg_shdepend sdepForm, Oid oldrole, Oid newrole)
{
	/* mirror AlterDatabaseOwner() privilege check */
	if (sdepForm->classid == DatabaseRelationId && oldrole != newrole &&
		!have_createdb_privilege())
		ereport(ERROR,
				(errcode(ERRCODE_INSUFFICIENT_PRIVILEGE),
				 errmsg("permission denied to change owner of database")));

	/* Issue the appropriate ALTER OWNER call */
	switch (sdepForm->classid)
	{
		case TypeRelationId:
			AlterTypeOwner_oid(sdepForm->objid, newrole, true);
			break;

		case NamespaceRelationId:
			AlterSchemaOwner_oid(sdepForm->objid, newrole);
			break;

		case RelationRelationId:

			/*
			 * Pass recursing = true so that we don't fail on indexes, owned
			 * sequences, etc when we happen to visit them before their parent
			 * table.
			 */
			ATExecChangeOwner(sdepForm->objid, newrole, true, AccessExclusiveLock);
			break;

		case DefaultAclRelationId:

			/*
			 * Ignore default ACLs; they should be handled by DROP OWNED, not
			 * REASSIGN OWNED.
			 */
			break;

		case UserMappingRelationId:
			/* ditto */
			break;

		case ForeignServerRelationId:
			AlterForeignServerOwner_oid(sdepForm->objid, newrole);
			break;

		case ForeignDataWrapperRelationId:
			AlterForeignDataWrapperOwner_oid(sdepForm->objid, newrole);
			break;

		case EventTriggerRelationId:
			AlterEventTriggerOwner_oid(sdepForm->objid, newrole);
			break;

		case PublicationRelationId:
			AlterPublicationOwner_oid(sdepForm->objid, newrole);
			break;

		case SubscriptionRelationId:
			AlterSubscriptionOwner_oid(sdepForm->objid, newrole);
			break;

			/* Generic alter owner cases */
		case CollationRelationId:
		case ConversionRelationId:
		case OperatorRelationId:
		case ProcedureRelationId:
		case LanguageRelationId:
		case LargeObjectRelationId:
		case OperatorFamilyRelationId:
		case OperatorClassRelationId:
		case ExtensionRelationId:
		case StatisticExtRelationId:
		case TableSpaceRelationId:
		case DatabaseRelationId:
		case TSConfigRelationId:
		case TSDictionaryRelationId:
			AlterObjectOwner_internal(sdepForm->classid,
									  sdepForm->objid,
									  newrole);
			break;

		default:
			elog(ERROR, "unexpected classid %u", sdepForm->classid);
			break;
	}
}
