// AUTO-DRAFT from postgres/postgres PR #9cd6fe0d0ab671626734cfd469c78578e3dfdf00
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR
					unsigned int inlen,
					void *userdata);
static bool initialize_dh(SSL_CTX *context, bool isServerStart);
static bool initialize_ecdh(SSL_CTX *context, bool isServerStart);
static const char *SSLerrmessageExt(unsigned long ecode, const char *replacement);
static const char *SSLerrmessage(unsigned long ecode);
static bool init_host_context(HostsLine *host, bool isServerStart, bool *hasWarned)
/* …（同文件无关代码省略）… */
	SSL_CTX_set_options(context, SSL_OP_NO_CLIENT_RENEGOTIATION);
#endif

	/* set up ephemeral DH and ECDH keys */
	if (!initialize_dh(context, isServerStart))
		goto error;
	if (!initialize_ecdh(context, isServerStart))
		goto error;

	/* set up the allowed cipher list for TLSv1.2 and below */
/* …（同文件无关代码省略）… */
static bool
init_host_context(HostsLine *host, bool isServerStart, bool *hasWarned)
{
	SSL_CTX    *ctx = SSL_CTX_new(TLS_method());

	if (!ctx)
	{
		ereport(isServerStart ? FATAL : LOG,
				(errmsg("could not create SSL context: %s",
						SSLerrmessage(ERR_get_error()))));
		goto error;
	}

	/*
	 * Call init hook (usually to set password callback) in case SNI hasn't
	 * been enabled. If SNI is enabled the hook won't operate on the actual
	 * TLS context used so it cannot function properly; we warn if one has
	 * been installed.
	 *
	 * If SNI is enabled, we set password callback based what was configured.
	 */
	if (!ssl_sni)
		(*openssl_tls_init_hook) (ctx, isServerStart);
	else
	{
		if (openssl_tls_init_hook != default_openssl_tls_init && !*hasWarned)
		{
			ereport(WARNING,
					errcode(ERRCODE_CONFIG_FILE_ERROR),
					errmsg("SNI is enabled; installed TLS init hook will be ignored"),
			/*- translator: first %s is a GUC, second %s contains a filename */
					errhint("TLS init hooks are incompatible with SNI. "
							"Set \"%s\" to \"off\" to make use of the hook "
							"that is currently installed, or remove the hook "
							"and use per-host passphrase commands in \"%s\".",
							"ssl_sni", HostsFileName));
			*hasWarned = true;
		}

		/*
		 * Set up the password callback, if configured.
		 */
		if (isServerStart)
		{
			if (host->ssl_passphrase_cmd && host->ssl_passphrase_cmd[0])
			{
				SSL_CTX_set_default_passwd_cb(ctx, ssl_external_passwd_cb);
				SSL_CTX_set_default_passwd_cb_userdata(ctx, host->ssl_passphrase_cmd);
			}
		}
		else
		{
			/*
			 * If ssl_passphrase_reload is true then ssl_passphrase_cmd cannot
			 * be NULL due to their parsing order, but just in case and to
			 * self-document the code we replicate the nullness checks.
			 */
			if (host->ssl_passphrase_reload &&
				(host->ssl_passphrase_cmd && host->ssl_passphrase_cmd[0]))
			{
				SSL_CTX_set_default_passwd_cb(ctx, ssl_external_passwd_cb);
				SSL_CTX_set_default_passwd_cb_userdata(ctx, host->ssl_passphrase_cmd);
			}
			else
			{
				/*
				 * If reloading and no external command is configured,
				 * override OpenSSL's default handling of passphrase-protected
				 * files, because we don't want to prompt for a passphrase in
				 * an already-running server.
				 */
				SSL_CTX_set_default_passwd_cb(ctx, dummy_ssl_passwd_cb);
			}
		}
	}

	/*
	 * Load and verify server's certificate and private key
	 */
	if (SSL_CTX_use_certificate_chain_file(ctx, host->ssl_cert) != 1)
	{
		ereport(isServerStart ? FATAL : LOG,
				(errcode(ERRCODE_CONFIG_FILE_ERROR),
				 errmsg("could not load server certificate file \"%s\": %s",
						host->ssl_cert, SSLerrmessage(ERR_get_error()))));
		goto error;
	}

	if (!check_ssl_key_file_permissions(host->ssl_key, isServerStart))
		goto error;


	/* used by the callback */
	ssl_is_server_start = isServerStart;

	/*
	 * OK, try to load the private key file.
	 */
	dummy_ssl_passwd_cb_called = false;

	if (SSL_CTX_use_PrivateKey_file(ctx,
									host->ssl_key,
									SSL_FILETYPE_PEM) != 1)
	{
		if (dummy_ssl_passwd_cb_called)
			ereport(isServerStart ? FATAL : LOG,
					(errcode(ERRCODE_CONFIG_FILE_ERROR),
					 errmsg("private key file \"%s\" cannot be reloaded because it requires a passphrase",
							host->ssl_key)));
		else
			ereport(isServerStart ? FATAL : LOG,
					(errcode(ERRCODE_CONFIG_FILE_ERROR),
					 errmsg("could not load private key file \"%s\": %s",
							host->ssl_key, SSLerrmessage(ERR_get_error()))));
		goto error;
	}

	if (SSL_CTX_check_private_key(ctx) != 1)
	{
		ereport(isServerStart ? FATAL : LOG,
				(errcode(ERRCODE_CONFIG_FILE_ERROR),
				 errmsg("check of private key failed: %s",
						SSLerrmessage(ERR_get_error()))));
		goto error;
	}

	/*
	 * Load CA store, so we can verify client certificates if needed.
	 */
	if (host->ssl_ca && host->ssl_ca[0])
	{
		STACK_OF(X509_NAME) * root_cert_list;

		if (SSL_CTX_load_verify_locations(ctx, host->ssl_ca, NULL) != 1 ||
			(root_cert_list = SSL_load_client_CA_file(host->ssl_ca)) == NULL)
		{
			ereport(isServerStart ? FATAL : LOG,
					(errcode(ERRCODE_CONFIG_FILE_ERROR),
					 errmsg("could not load root certificate file \"%s\": %s",
							host->ssl_ca, SSLerrmessage(ERR_get_error()))));
			goto error;
		}

		/*
		 * Tell OpenSSL to send the list of root certs we trust to clients in
		 * CertificateRequests.  This lets a client with a keystore select the
		 * appropriate client certificate to send to us.  Also, this ensures
		 * that the SSL context will "own" the root_cert_list and remember to
		 * free it when no longer needed.
		 */
		SSL_CTX_set_client_CA_list(ctx, root_cert_list);
	}

	/*----------
	 * Load the Certificate Revocation List (CRL).
	 * http://searchsecurity.techtarget.com/sDefinition/0,,sid14_gci803160,00.html
	 *----------
	 */
	if (ssl_crl_file[0] || ssl_crl_dir[0])
	{
		X509_STORE *cvstore = SSL_CTX_get_cert_store(ctx);

		if (cvstore)
		{
			/* Set the flags to check against the complete CRL chain */
			if (X509_STORE_load_locations(cvstore,
										  ssl_crl_file[0] ? ssl_crl_file : NULL,
										  ssl_crl_
